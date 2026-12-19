"""The imports of the Mac slice's ELF image (engine/mac/image.h).

mac_imports.py OUT SDK'S-LIBRARY OBJECT... [--aliases FILE] writes OUT, assembly that
defines each name the objects read and none of them defines: a function as a
jump through a word the loader fills, and a name of DATA as its bytes, which
the loader copies. A function's address is so one in the image, and a 32-bit
word can hold it. OUT holds the image's header, mac_image, too. NM names the
nm that reads the objects. The library is the SDK's .tbd of the system's
own, whose names stubs.py's spelled() takes a name of a header's to."""
import os
import re
import subprocess
import sys
from pathlib import Path

from stubs import LINKER, exports, spelled

# the C library's data the host's C reads, and its bytes, which the loader
# copies once: so only words that keep their value. Any other name is taken
# as a function, and the loader stops where the library's is no code
DATA = {'__stdinp': 8, '__stdoutp': 8, '__stderrp': 8, '__stack_chk_guard': 8}
# what the linker gives: a section's bounds, and --wrap's names
GIVEN = re.compile(r'__(?:start|stop|real|wrap)_\w+')


def undefined(objects):
    """the names the objects read and none defines, sorted"""
    out = subprocess.run([os.environ.get('NM', 'nm'), '-A', '-g', *objects], capture_output=True, text=True,
                         check=True).stdout
    defined, read = set(), set()
    for line in out.splitlines():
        kind, name = line.split()[-2:]
        (read if kind == 'U' else defined if kind not in 'wv' else set()).add(name)
    return sorted(name for name in read - defined - LINKER if not GIVEN.fullmatch(name))


def main(out, library, *args):
    given = exports(library)
    aliases = set()
    if '--aliases' in args:
        at = args.index('--aliases')
        aliases = {line.split()[0] for line in Path(args[at + 1]).read_text().splitlines() if line.strip()}
        args = args[:at] + args[at + 2:]
    names = [name for name in undefined(args) if name not in aliases]
    text, data, table, strings = [], [], [], []
    for i, name in enumerate(names):
        strings.append(f'.Lname{i}: .asciz "{spelled(name, given)}"')
        if name in DATA:
            data += [f'.globl "{name}"', f'.type "{name}", %object', f'.size "{name}", {DATA[name]}', '.balign 16',
                     f'"{name}": .zero {DATA[name]}']
            table.append(f'.quad .Lname{i}, "{name}", {DATA[name]}')
            continue
        data += ['.balign 8', f'.Lslot{i}: .quad 0']
        text += [f'.globl "{name}"', f'.type "{name}", %function', f'"{name}":', f'    adrp x16, .Lslot{i}',
                 f'    ldr x16, [x16, :lo12:.Lslot{i}]', '    br x16', f'.size "{name}", . - "{name}"']
        table.append(f'.quad .Lname{i}, .Lslot{i}, 0')
    Path(out).write_text('\n'.join([
        '// the game image\'s imports, as engine/tools/mac_imports.py writes them', '.text', '.balign 4', *text, '.data',
        *data, '.balign 8', '.Limports:', *table, '.globl mac_image', '.type mac_image, %object', 'mac_image:',
        f'.quad .Limports, {len(names)}, __init_array_start, __init_array_end, main, native_image_file, '
        'native_image_bytes',
        '.size mac_image, . - mac_image', '.section .rodata', *strings]) + '\n')
    print(f'{out}: {len(names)} imports')


if __name__ == '__main__':
    main(*sys.argv[1:])
