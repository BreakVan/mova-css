"""Pack the ICO as a relocatable AMD64 .rsrc object for GNU ld."""
from pathlib import Path
from struct import pack, unpack_from

ico = Path("assets/MovaSource.ico").read_bytes()
reserved, kind, count = unpack_from("<HHH", ico)
assert (reserved, kind) == (0, 1) and count
group = bytearray(ico[:6])
icons = {}
for i in range(count):
    entry = 6 + 16*i
    size, offset = unpack_from("<II", ico, entry+8)
    icons[i+1] = ico[offset:offset+size]
    assert len(icons[i+1]) == size
    group.extend(ico[entry:entry+12] + pack("<H", i+1))

section = bytearray()
leaves = []
def directory(items):
    pos = len(section)
    section.extend(pack("<IIHHHH", 0, 0, 0, 0, 0, len(items)))
    section.extend(bytes(8*len(items)))
    for index, (key, value) in enumerate(items.items()):
        node = isinstance(value, dict)
        dest = len(section) | (0x80000000 if node else 0)
        start = pos + 16 + 8*index
        section[start:start+8] = pack("<II", key, dest)
        if node:
            directory(value)
        else:
            leaves.append((dest, value))
            section.extend(bytes(16))

directory({3: {k: {0: image} for k, image in icons.items()}, 14: {1: {0: group}}})
relocs = bytearray()
for entry, payload in leaves:
    section[entry:entry+16] = pack("<IIII", len(section), len(payload), 0, 0)
    relocs.extend(pack("<IIH", entry, 0, 3))  # IMAGE_REL_AMD64_ADDR32NB
    section.extend(payload)
    section.extend(bytes(-len(section) % 4))
ptr = 60 + len(section)
header = pack("<HHIIIHH", 0x8664, 1, 0, ptr+len(relocs), 1, 0, 0)
info = pack("<8sIIIIIIHHI", b".rsrc", 0, 0, len(section), 60, ptr, 0, len(leaves), 0, 0x40300040)
symbol = pack("<8sIhHBBI", b".rsrc", 0, 1, 0, 3, 0, 4)
Path("icon.o").write_bytes(header + info + section + relocs + symbol)
