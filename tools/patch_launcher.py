# patch_launcher.py <launcher> <library>: makes the port's 4.0.5 launcher run PvZ Fusion 4.2 and load the add-on.
import struct
import sys

# The launcher reaches a few functions and values inside the game by their position, and 4.2 has them elsewhere. Each line is
# where the launcher holds a position (two instructions that load it), the register, the 4.0.5 position and the 4.2 one.
MOVED = [
    (0x5428, 22, 0x774F54, 0x788D1C),    # engine: sound output
    (0x54AC, 22, 0x66E730, 0x680D50),    # engine: frame timing
    (0x5508, 22, 0xE58E3C, 0xE7A050),    # engine: which Android sound system there is
    (0x5688, 22, 0x694A0C, 0x6A702C),    # engine: a function the launcher replaces at start
    (0xDE5C, 9, 0x4D5DAB0, 0x51E81D0),   # game: stopping threads while memory is cleaned up
    (0xDE70, 12, 0x4F83F70, 0x540FA60),  # game: the same
    (0xDE98, 8, 0x4F83F70, 0x540FA60),   # game: the same
]

path, library = sys.argv[1], sys.argv[2].encode()
data = bytearray(open(path, "rb").read())


def load(value, high, register):
    return (0x72A00000 if high else 0x52800000) | (value << 5) | register


for place, register, old, new in MOVED:
    for half in (0, 1):
        at = place + 4 * half
        if struct.unpack("<I", data[at:at + 4])[0] != load(old >> 16 * half & 0xFFFF, half, register):
            raise SystemExit(f"This isn't the launcher this was made for (at {at:#x}).")
        data[at:at + 4] = struct.pack("<I", load(new >> 16 * half & 0xFFFF, half, register))

# Add the library to the launcher's load list, in the spare room after its header.
assert struct.unpack("<I", data[:4])[0] == 0xFEEDFACF
count, size = struct.unpack("<II", data[16:24])
end, at, first, names = 32 + size, 32, len(data), []
for _ in range(count):
    command, length = struct.unpack("<II", data[at:at + 8])
    if command == 0x19:  # a segment: note where its first section starts
        for i in range(struct.unpack("<I", data[at + 64:at + 68])[0]):
            section, = struct.unpack("<I", data[at + 120 + 80 * i:at + 124 + 80 * i])
            first = min(first, section or first)
    if command == 0xC:
        names.append(bytes(data[at + 24:at + length]).split(b"\0")[0])
    at += length
length = (24 + len(library) + 1 + 7) // 8 * 8
assert library not in names, "already there"
assert end + length <= first and not any(data[end:end + length]), "no room"
data[end:end + length] = struct.pack("<IIIIII", 0xC, length, 24, 2, 0x10000, 0x10000) + library.ljust(length - 24, b"\0")
data[16:24] = struct.pack("<II", count + 1, size + length)
open(path, "wb").write(data)
