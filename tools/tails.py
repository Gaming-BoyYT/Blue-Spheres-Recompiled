"""Extract only the Tails special-stage tiles and their frame tables."""
import hashlib
from pathlib import Path
import sys
from zipfile import ZipFile

with ZipFile(sys.argv[1]) as archive:
    member, = archive.infolist()
    if member.file_size != 0x200000:
        sys.exit("Expected Sonic 3 USA")
    rom = archive.read(member)
if hashlib.sha256(rom).hexdigest() != "d6404843c5ba32486f4c8c744acb7e1932069376960d886b1de37969787d3f9c":
    sys.exit("Unsupported Sonic 3 revision")

# Strip the $200000 lock-on base from the S&K address operands.
base = 0x8F95A
data = bytearray(0x911CE - base)


def copy(start, size):
    if not base <= start < start + size <= base + len(data):
        sys.exit("Sprite reference outside Tails bank")
    data[start-base:start-base+size] = rom[start:start+size]


def word(address):
    copy(address, 2)
    return int.from_bytes(rom[address:address+2], "big")


for art, maps, plc, count in [(base, 0x908BA, 0x908D2, 11),
                              (0x909E8, 0x910E8, 0x91106, 14)]:
    for frame in range(1, count+1):
        mapping = maps + word(maps + frame*2)
        copy(mapping+2, word(mapping)*6)
        cues = plc + word(plc + frame*2)
        for i in range(word(cues)):
            spec = word(cues + 2 + i*2)
            copy(art + (spec & 4095)*32, ((spec >> 12)+1)*32)

Path(sys.argv[2]).write_text("static constexpr unsigned char tailsBank[] = {\n" +
                            ",".join(map(str, data)) + "\n};\n")
