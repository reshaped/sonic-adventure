import hashlib
import struct
import unittest
from pathlib import Path
from unittest import mock

import qsound
from support import tree

# a firmware as AICAflow's header describes one: the magic at 0x20, and its own size 12 bytes on
FIRMWARE = bytearray(64)
FIRMWARE[0x20:0x24] = b'AFR2'
struct.pack_into('<I', FIRMWARE, 0x2C, len(FIRMWARE))
FIRMWARE = bytes(FIRMWARE)
# a table of 32 places, four coefficients each in a 32-bit word, and a driver that holds it where the SDK's does
WORDS = [8 * (index % 4096) for index in range(128)]
TABLE = struct.pack('<128I', *WORDS)
DRIVER = (b'SDRV' + bytes(qsound.TABLE - 4) + TABLE).ljust(qsound.TABLE + 600, b'\xee')


def written(firmware=FIRMWARE, driver=DRIVER, known=TABLE):
    """OUT's bytes, as qsound.py writes them from firmware and driver, where the table it knows is known."""
    with tree({'aicaflow.drv': firmware, 'MASARU.DRV': driver}), \
            mock.patch.object(qsound, 'TABLE_HASH', hashlib.sha256(known).hexdigest()):
        qsound.main(['aicaflow.drv', 'MASARU.DRV', 'out.drv'])
        return Path('out.drv').read_bytes()


class Write(unittest.TestCase):
    def test_writes_the_firmware_the_tag_and_the_table_in_16_bit_words(self):
        self.assertEqual(written(), FIRMWARE + b'QSND' + struct.pack('<128H', *WORDS))

    def test_knows_the_sdk_drivers_table_by_one_hash(self):
        self.assertRegex(qsound.TABLE_HASH, r'\A[0-9a-f]{64}\Z')


class Refuse(unittest.TestCase):
    def refused(self, problem, **given):
        with self.assertRaises(SystemExit) as raised:
            written(**given)
        self.assertEqual(str(raised.exception).split(': ', 1)[1], problem)

    def test_a_firmware_that_isnt_aicaflows(self):
        self.refused("aicaflow.drv: not AICAflow's firmware", firmware=bytes(64))
        self.refused("aicaflow.drv: not AICAflow's firmware", firmware=FIRMWARE[:0x2C])

    def test_a_firmware_whose_size_isnt_its_headers(self):
        self.refused('aicaflow.drv: holds 65 bytes, and its header gives 64', firmware=FIRMWARE + b'\0')

    def test_a_driver_that_isnt_the_sdks(self):
        self.refused("MASARU.DRV: not the SDK's sound driver", driver=b'AFR2' + DRIVER[4:])
        self.refused("MASARU.DRV: not the SDK's sound driver", driver=DRIVER[:qsound.TABLE + 508])

    def test_a_table_it_doesnt_know(self):
        self.refused("MASARU.DRV: its table of QSound's places isn't the one this tool knows",
                     known=TABLE[:-1] + b'\x01')

    def test_a_word_that_is_no_coefficient(self):
        for word in (0x8000, 0x7FF9):
            table = TABLE[:4 * 9] + struct.pack('<I', word) + TABLE[4 * 10:]
            driver = DRIVER[:qsound.TABLE] + table + DRIVER[qsound.TABLE + 512:]
            with self.subTest(word=word):
                self.refused(f'MASARU.DRV: place 2: {word:#x} is no coefficient', driver=driver, known=table)


if __name__ == '__main__':
    unittest.main()
