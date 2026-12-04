"""Build a focused Dreamcast test ELF from make dc's objects, which make brings up to date first, so that the ELF
links the tree's code as it stands. It runs from the tree's root, wherever it is started. MAKE names the make it
runs: gmake on macOS (README.md#build).

Boot the ELF in Flycast with its HLE BIOS or load it on a console. The mesh and readout tests set result to 1
on success and to the failed check plus one otherwise.
"""
import argparse
import os
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory


ROOT = Path(__file__).resolve().parents[2]
DC = Path('build/dc')
SDK = DC / 'sdk'
CASES = {
    'mesh': ('dc_mesh', ('src/collision/mesh', 'src/collision/polygon'),
             ('njPushMatrix', 'njRotateX', 'njRotateY', 'njRotateZ', 'njScaleV'), ('memcpy', 'memset')),
    'readout': ('dc_readout', ('engine/dc/overlay',), ('njDebug', 'kmvertex_kamui_lib'),
                ('memcpy', 'memset', 'strlen', 'strcpy', 'strcmp', 'memcmp', 'r_strcmp', 'r_s_scpy', 'r_q_scpy')),
}


def build(case, output):
    output = output.resolve()
    os.chdir(ROOT)
    tools = Path(os.environ.get('SH_ELF', 'tools/sh-elf')) / 'bin'
    source, objects, ninja, runtime = CASES[case]
    objects = [*(DC / (n + '.o') for n in objects), *(SDK / 'ninja' / (n + '.o') for n in ninja),
               *(SDK / 'runtime' / (n + '.o') for n in runtime)]
    subprocess.run([os.environ.get('MAKE', 'make'), *objects, DC / 'src/system/util.o', DC / 'sh4zam/libsh4zam.a'],
                   check=True)
    with TemporaryDirectory() as directory:
        if case == 'readout':
            formatter = Path(directory) / 'format.o'
            subprocess.run([tools / 'sh-elf-ld', '-EL', '-r', '--gc-sections', '-u', '_string_vformat',
                            DC / 'src/system/util.o', '-o', formatter], check=True)
            objects.append(formatter)
        script = Path(directory) / 'test.ld'
        script.write_text('SECTIONS { . = 0x8c010000; .text : { *(.text.boot) *(.text*) } '
                          '.rodata : { *(.rodata*) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } }')
        subprocess.run([tools / 'sh-elf-gcc', '-std=gnu17', '-ml', '-m4-single-only', '-Os', '-fpack-struct=4',
                        '-ffunction-sections', '-fdata-sections', '-fno-builtin', '-nostdlib', '-DNONMATCHING',
                        '-Isdk/include', '-Isrc', '-I.', '-Wl,-e,_start,--gc-sections', '-T', script, '-o', output,
                        f'engine/tests/{source}.c', *objects, DC / 'sh4zam/libsh4zam.a', '-lgcc'], check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='action', required=True)
    elf = commands.add_parser('build')
    elf.add_argument('case', choices=CASES)
    elf.add_argument('output', type=Path)
    args = parser.parse_args()
    build(args.case, args.output)
