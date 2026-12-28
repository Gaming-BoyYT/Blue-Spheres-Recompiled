"""Cross-check reached spans with GNU 68000 tools and assemble lock-on code."""
from pathlib import Path
import os
import re
import subprocess
import sys
from disassemble import load, symbols, notes

data = load(sys.argv[1])
out = Path('build/disasm')
gnu = Path('build/gnu/usr').resolve()
env = dict(os.environ, LD_LIBRARY_PATH=str(gnu/'lib/x86_64-linux-gnu'))


def run(name, *args):
    exe = gnu/'bin'/('m68k-linux-gnu-' + name)
    return subprocess.check_output([exe if exe.exists() else exe.name, *args], env=env, text=True)


expected = {}
spans = []
for line in (out/'sonic-knuckles.lst').read_text().splitlines():
    if not re.match(r'^[0-9A-F]{6} ', line):
        continue
    address, raw = line.split()[:2]
    pc = int(address, 16)
    expected[pc] = bytes.fromhex(raw)
    if not spans or spans[-1][1] != pc:
        spans.append([pc, pc])
    spans[-1][1] += len(expected[pc])

decoded = {}
asm = {}
piece = Path('build/span.bin')
for start, end in spans:
    piece.write_bytes(data[start:end])
    result = run('objdump', '-D', '-z', '-b', 'binary', '-m', 'm68k:68000',
                 '--insn-width=12', f'--adjust-vma={start}', piece)
    for line in result.splitlines():
        if not re.match(r'^\s*[0-9a-f]+:\t', line):
            continue
        address, raw, text = line.split('\t', 2)
        pc = int(address[:-1], 16)
        decoded[pc] = bytes.fromhex(raw)
        asm[pc] = text.strip()

diff = sorted(i for i in expected.keys() | decoded.keys() if expected.get(i) != decoded.get(i))
Path('build/boundary-diff.txt').write_text(''.join(f'{i:06x} {asm.get(i)}\n' for i in diff))
print(len(spans), 'spans,', len(expected), 'Capstone instructions,', len(diff), 'boundary differences')


def assemble(start, end):
    name = symbols[start]
    lines = ['.text', '.globl ' + name, name + ':']
    for pc in sorted(i for i in asm if start <= i < end):
        text = asm[pc]
        if text.startswith(("jsr 0x","jmp 0x")) and len(decoded[pc]) == 6:
            text += ":l"
        text = re.sub(r"%pc@\(0x([0-9a-f]+)",lambda m: "%%pc@(.%+d" % (int(m[1],16)-pc), text)
        if text.startswith("lea 0x") and len(decoded[pc]) == 6:
            text = text.replace(",",":l,",1)
        # GAS sign-extends negative byte immediates into the unused high byte.
        text = re.sub(r"^(\w+b) #-(\d+),", lambda m: f"{m[1]} #{256-int(m[2])},", text)
        if text.startswith('.') or pc in diff:
            raise ValueError(hex(pc))
        if re.match(r'^(b(ra|sr|hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le)[sw]?|db[a-z]+) ', text):
            text = re.sub(r'0x([0-9a-f]+)$', lambda m: '.L'+m[1] if start <= int(m[1],16) < end
                          else '.%+d' % (int(m[1],16)-pc), text)
        if pc in notes:
            lines.append('| ' + notes[pc])
        lines.append(f'.L{pc:x}:\t{text}')
    src = out/(name+'.s')
    src.write_text('\n'.join(lines)+'\n')
    run('as', '-m68000', '-o', 'build/check.o', src)
    run('objcopy', '-O', 'binary', '-j', '.text', 'build/check.o', 'build/check.bin')
    result = Path('build/check.bin').read_bytes()
    if result != data[start:end]:
        raise ValueError(f'{name} mismatch, emitted {len(result)}, expected {end-start}')
    print(name, len(result), 'bytes match')


assemble(0x4cd18, 0x4ce6e)
assemble(0x4cca6, 0x4ccfe)
assemble(0x384, 0x3c0)
assemble(0x418, 0x43a)
assemble(0x86c8, 0x87ba)
assemble(0x9580, 0x972e)
assemble(0x972e, 0x98b0)
symbols[0x9e34] = "TouchBlueSphere"
symbols[0x9e04] = "TouchRing"
assemble(0x9e04, 0x9e2e)
assemble(0x9e34, 0x9e88)
assemble(0x9ebc, 0x9f44)
if diff:
    raise SystemExit('See build/boundary-diff.txt')
