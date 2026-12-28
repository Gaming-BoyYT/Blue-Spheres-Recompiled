"""Static recursive traversal of the World S&K cartridge. Never run input code."""
from collections import deque
import hashlib
from pathlib import Path
import re
import sys
import zipfile

from capstone import Cs, CS_ARCH_M68K, CS_MODE_BIG_ENDIAN, CS_MODE_M68K_000


def load(path):
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as archive:
            entry, = archive.infolist()
            if entry.file_size not in (0x200000, 0x280000):
                raise ValueError("Wrong cartridge size")
            with archive.open(entry) as image:
                data = image.read(0x200000)
    else:
        with open(path, 'rb') as image:
            data = image.read(0x200000)
    if hashlib.sha256(data).hexdigest() != '6e12e6b33c26ebfcd0be433251d21cf6284eafe9f71b027bda3767ae59affec1':
        raise ValueError("Expected Sonic & Knuckles (World) at offset zero")
    return data


# Entry points include callbacks and game modes reached through indirect jumps.
symbols = {
    0x206: 'Reset', 0x354: 'CompareSystemName', 0x384: 'CheckLockOnSerial',
    0x3ac: 'Sonic2Or3', 0x418: 'BlueSpheresStartup', 0x43a: 'ChecksumRoutine',
    0x494: 'StandardStartup', 0x4b6: 'GameLoop', 0x81c6: 'SpecialStage',
    0x86c8: 'LoadBlueSpheresChunks', 0x8716: 'NextQuadrant',
    0x8faa: 'PlayerInit', 0x9e88: 'DecrementBlueCount',
    0x9ebc: 'SphereToRings', 0x9f44: 'FindRedSphereLoop',
    0x903e: 'PlayerUpdate', 0x9580: 'MovePlayer', 0x972e: 'CollideCell',
    0x4c97e: 'BlueSpheresTitle', 0x4cca6: 'CheckCampaignSerial',
    0x4ccdc: 'CampaignInit', 0x4cd18: 'CartridgeLevel',
    0x4cde6: 'PackHeaderFlags', 0x4da7e: 'BlueSpheresResults',
    0x4ddaa: 'PerfectAdvance',
}
notes = {
    0x38c: 'compare 14 bytes against exclusions at $3C0',
    0x41a: 'save system header match flag',
    0x430: 'mode $2C dispatches through $4C6 + $2C',
    0x86c8: 'second longword at $1E4078 points to Kosinski block',
    0x4ccae: '13-byte comparison, DBRA outer loop initialized to 3',
    0x4ccf4: 'initial quadrants 00 01 02 03',
    0x4cd18: 'serial in upper cartridge window',
    0x9e4e: 'temporary tile $0A while testing for a closed loop',
    0x9e56: 'replace with ring on success',
    0x4ce28: 'quadrant 1 = (3*n + 1) mod 127',
    0x4ce48: 'quadrant 2 = (5*n + 2) mod 126',
    0x4ce6a: 'quadrant 3 = (7*n + 3) mod 125',
    0x4cd62: 'month field at upper ROM + $11C',
}
branches = set('bra bsr bhi bls bcc bcs bne beq bvc bvs bpl bmi bge blt bgt ble bhs blo'.split())


def walk(data, starts):
    decoder = Cs(CS_ARCH_M68K, CS_MODE_BIG_ENDIAN | CS_MODE_M68K_000)
    queue = deque(starts)
    code, occupied, edges, stops = {}, set(), [], []
    while queue:
        pc = queue.popleft()
        while 0x200 <= pc < len(data) and pc not in code:
            if pc % 2 or pc in occupied:
                stops.append((pc, 'misaligned or overlapping entry'))
                break
            ins = next(decoder.disasm_lite(data[pc:pc+16], pc, 1), None)
            if not ins or ins[2].startswith('dc.'):
                stops.append((pc, 'undecoded'))
                break
            _, size, mnemonic, args = ins
            end = pc + size
            if any(i in occupied for i in range(pc, end)):
                stops.append((pc, 'overlap'))
                break
            occupied.update(range(pc, end))
            op = mnemonic.split('.')[0]
            code[pc] = (data[pc:end].hex(), mnemonic, args)
            if op in branches or op.startswith('db') or op in ('jsr', 'jmp'):
                dest = args.split(', ')[-1]
                match = re.fullmatch(r'\$([0-9a-f]+)(?:\.[wl]|\(pc\))?', dest)
                if match:
                    target = int(match[1], 16)
                    edges.append((pc, target, op))
                    if 0x200 <= target < len(data):
                        queue.append(target)
                else:
                    stops.append((pc, 'indirect ' + mnemonic + ' ' + args))
            if op in ('rts', 'rte', 'rtr', 'jmp', 'bra', 'stop', 'illegal'):
                break
            # Object slots begin with a longword callback. Limit register
            # writes to known stage objects to avoid treating constants as code.
            if mnemonic == 'move.l' and data[pc:pc+2] == bytes.fromhex('21fc'):
                slot = int.from_bytes(data[pc+6:pc+8], 'big') - 0xb000
                if 0 <= slot < 0x1000 and slot % 0x4a == 0:
                    callback = int.from_bytes(data[pc+2:pc+6], 'big')
                    if 0x200 <= callback < len(data) and callback % 2 == 0:
                        edges.append((pc, callback, 'object-slot'))
                        queue.append(callback)
            if 0x8df8 <= pc < 0x9580 or 0x4ceaa <= pc < 0x4da7e:
                if re.fullmatch(r'move[.]l #[$][0-9a-f]+, [(]a[01][)]', mnemonic + ' ' + args):
                    callback = int.from_bytes(data[pc+2:pc+6], 'big')
                    if 0x200 <= callback < len(data) and callback % 2 == 0:
                        edges.append((pc, callback, 'object-update'))
                        queue.append(callback)
            pc = end
    return code, edges, stops


def main():
    data = load(sys.argv[1])
    out = Path(sys.argv[2] if len(sys.argv) > 2 else 'build/disasm')
    out.mkdir(parents=True, exist_ok=True)
    def long(addr):
        return int.from_bytes(data[addr:addr+4], 'big')
    vectors = [long(i) for i in range(4, 256, 4)]
    modes = [long(i) for i in range(0x4c6, 0x51a, 4)]
    assert vectors[0] == 0x206 and modes[11:14] == [0x4c97e, 0x4da7e, 0x81c6]
    tables = {0x4c2: modes, 0x9df2: [long(0x9dfc), long(0x9e00)],
              0x9a1a: [long(0x996a), long(0x9976)],
              0x9ad2: [long(0x996a), long(0x9976)]}
    symbols[long(0x9dfc)] = 'TouchRing'
    symbols[long(0x9e00)] = 'TouchBlueSphere'
    callbacks = [addr for targets in tables.values() for addr in targets]
    code, edges, stops = walk(data, list(symbols) + callbacks + vectors)
    for site, targets in tables.items():
        if code[site][1] != 'jsr':
            raise ValueError('Dispatch opcode mismatch')
        edges.extend((site, t, 'dispatch') for t in targets)
    stops = [(addr, reason) for addr, reason in stops if addr not in tables]
    labels = {addr: f'loc_{addr:06X}' for _, addr, _ in edges}
    labels.update(symbols)
    with (out/'sonic-knuckles.lst').open('w') as listing, (out/'blue-spheres.lst').open('w') as focus:
        for addr, (raw, op, args) in sorted(code.items()):
            line = f'{addr:06X}  {raw:22} {op:10} {args}'
            if addr in notes:
                line += '  ; ' + notes[addr]
            if addr in labels:
                line = f'\n{labels[addr]}:\n' + line
            print(line, file=listing)
            if addr < 0x51a or 0x81c6 <= addr < 0xa85e or 0x4c8e4 <= addr < 0x4de68:
                print(line, file=focus)
    with (out/'edges.tsv').open('w') as stream:
        for pc, target, kind in sorted(edges):
            print(f'{pc:06X}\t{target:06X}\t{kind}', file=stream)
    with (out/'unresolved.tsv').open('w') as stream:
        for pc, reason in sorted(set(stops)):
            print(f'{pc:06X}\t{reason}', file=stream)
    # Keep confirmed data separate from instruction streams.
    with (out/'tables.lst').open('w') as stream:
        for base, width, count, label in [
                (0x3c0,14,4,'ExcludedSerials'), (0x3f8,16,2,'Systems'),
                (0x4c6,4,21,'GameModes'), (0x87ba,8,4,'QuadrantTransforms'),
                (0x9dfc,4,2,'CollisionHandlers'), (0x4ccfe,13,2,'CampaignSerials'),
                (0x4ce6e,4,15,'Months'), (0x1e4078,4,2,'LayoutPointers')]:
            print(label + ':', file=stream)
            for addr in range(base,base+count*width,width):
                entry = data[addr:addr+width]
                text = repr(entry.decode('ascii')) if entry.isascii() and all(c >= 32 for c in entry) else ''
                print(f'{addr:06X}  {entry.hex():32} {text}', file=stream)
    required = {(0x3aa,0x418), (0x4ccd8,0x4cd18), (0x9e52,0x9ebc),
                (0x9ec4,0x9f44), (0x4c2,0x81c6), (0x9038,0x903e)}
    if required - {(a,b) for a,b,_ in edges}:
        raise ValueError('Missing control-flow references')
    for start, end in [(0x86c8,0x87ba),(0x9580,0x972e),(0x384,0x3c0),(0x4cca6,0x4ccfe),(0x4cd18,0x4ce6e)]:
        recovered = b''.join(bytes.fromhex(code[i][0]) for i in sorted(code) if start <= i < end)
        if recovered != data[start:end]:
            raise ValueError(f'Incomplete decoding at {start:X}')
    print(len(code), 'instructions,', len(edges), 'references,', len(set(stops)), 'unresolved sites')


if __name__ == '__main__':
    main()
