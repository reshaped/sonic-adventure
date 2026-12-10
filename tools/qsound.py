"""Write the sound driver file of a disc whose sound is AICAflow's: its
firmware, then the table of QSound's places the SDK's driver holds.

FIRMWARE is AICAflow's firmware, whose header gives its own size, and DRIVER
the disc's SONICADV/MASARU.DRV as Sega wrote it. OUT takes FIRMWARE's bytes,
then TAG, then the table: each of its 32 places is four coefficients of the
DSP program's, 16 bits each, low byte first. The game reads the file whole
and starts AICAflow from its head; engine/dc/aicaflow/fx.c finds the table
where the firmware ends, and gives a QSound channel the coefficients of the
place sdQsndSetPos names.

The SDK's driver holds each coefficient in a 32-bit word, at one place in
its file. Reject each of the following:

- a FIRMWARE that isn't AICAflow's, or whose size isn't the one its header
  gives;
- a DRIVER that isn't the SDK's driver, or whose table isn't the one this
  tool knows by its hash;
- a coefficient that doesn't fit 16 bits, or that sets one of the three low
  bits the DSP has none of.
"""

import argparse
import hashlib
import struct
import sys

from tool import content, fail, save

# AICAflow's firmware: its header's place, the magic the header begins with,
# and where the header gives the bytes the firmware loads
FIRMWARE_HEADER = 0x20
FIRMWARE_MAGIC = b'AFR2'
FIRMWARE_SIZE = FIRMWARE_HEADER + 12
# the SDK's driver: the magic its file begins with, and its table's place,
# count of places and hash
DRIVER_MAGIC = b'SDRV'
TABLE = 0x3C10
PLACES = 32
COEFFICIENTS = 4
TABLE_HASH = 'b5fa57f70a93c96ea83c527ee99e3bb601dc146705641b1b4843a3a02c9005e8'
# what the table follows in OUT
TAG = b'QSND'


def places(driver, name):
    """The table of the SDK's driver, driver's bytes, as OUT holds it. name
    is the driver's path, for a failure."""
    size = PLACES * COEFFICIENTS * 4
    table = driver[TABLE:TABLE + size]
    if driver[:4] != DRIVER_MAGIC or len(table) != size:
        fail(f"{name}: not the SDK's sound driver")
    if hashlib.sha256(table).hexdigest() != TABLE_HASH:
        fail(f"{name}: its table of QSound's places isn't the one this tool knows")
    words = struct.unpack(f'<{PLACES * COEFFICIENTS}I', table)
    for index, word in enumerate(words):
        if word >= 0x8000 or word & 7:
            fail(f'{name}: place {index // COEFFICIENTS}: {word:#x} is no coefficient')
    return struct.pack(f'<{len(words)}H', *words)


def firmware(data, name):
    """data, AICAflow's firmware, checked. name is its path, for a failure."""
    if len(data) < FIRMWARE_SIZE + 4 or data[FIRMWARE_HEADER:FIRMWARE_HEADER + 4] != FIRMWARE_MAGIC:
        fail(f"{name}: not AICAflow's firmware")
    size, = struct.unpack_from('<I', data, FIRMWARE_SIZE)
    if size != len(data):
        fail(f'{name}: holds {len(data)} bytes, and its header gives {size}')
    return data


def main(argv):
    parser = argparse.ArgumentParser(prog='qsound', description=__doc__.split('\n\n')[0])
    parser.add_argument('firmware', metavar='FIRMWARE', help="AICAflow's firmware, firmware/aicaflow.drv of its checkout")
    parser.add_argument('driver', metavar='DRIVER', help="the disc's SONICADV/MASARU.DRV, as Sega wrote it")
    parser.add_argument('out', metavar='OUT', help="where to write the disc's new SONICADV/MASARU.DRV")
    args = parser.parse_args(argv)
    head = firmware(content(args.firmware), args.firmware)
    save(args.out, head + TAG + places(content(args.driver), args.driver))


if __name__ == '__main__':
    main(sys.argv[1:])
