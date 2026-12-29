# relabel.py <data.unity3d> <new data.unity3d> <global-metadata.dat> <new metadata>: writes the moved keys into the game's own text.
# Every change keeps its length, so only the packed blocks holding it are rewritten.
import ctypes, struct, sys
src, dst, meta, meta2 = sys.argv[1:5]
def key(before, old, new, after=b''): return (before + old + after, before + new + after)
tip = lambda what: b'quickly ' + what + b', you can use the <color=#77FFF8>\\"'
DATA = [
    key(b'<size=20>Hotkey: ', b'1', b'X'), key(b'<size=20>Hotkey: ', b'2', b'G'), key(b'<size=20>Hotkey: ', b'4', b'M'), key(b'<size=20>Hotkey: ', b'5', b'N'),
    key(b'<size=12>Slow Mode\nHotkey: ', b'3', b'~'),
    key(tip(b'access the shovel'), b'1', b'X'), key(tip(b'access the Gloves'), b'2', b'G'), key(tip(b'access the mallet'), b'4', b'M'),
    key(tip(b'access the Wheelbarrow'), b'5', b'N'), key(tip(b'toggle Slow Mode'), b'3', b'~'),
]
META = [(b'press 1, 2, or E on the keyboard', b'press X, G, or E on the keyboard')]
lib = ctypes.CDLL('/usr/lib/libcompression.dylib')
lib.compression_decode_buffer.restype = lib.compression_encode_buffer.restype = ctypes.c_size_t
def un(b, n, kind):
    if kind == 0: return b
    assert kind in (2, 3), kind
    o = ctypes.create_string_buffer(n)
    assert lib.compression_decode_buffer(o, ctypes.c_size_t(n), b, ctypes.c_size_t(len(b)), None, 0x101) == n
    return o.raw
def pack(b):
    o = ctypes.create_string_buffer(len(b) * 2 + 4096)
    n = lib.compression_encode_buffer(o, ctypes.c_size_t(len(o)), b, ctypes.c_size_t(len(b)), None, 0x101)
    assert n and un(o.raw[:n], len(b), 2) == b
    return o.raw[:n]
d = open(src, 'rb').read()
p = d.index(b'\0') + 5
for _ in range(2): p = d.index(b'\0', p) + 1
head = p
size, cs, us, fl = struct.unpack('>QIII', d[p:p + 20])
assert size == len(d) and fl & 0x80 and not fl & 0x200, hex(fl)
start = (p + 20 + 15) & ~15
info = bytearray(un(d[len(d) - cs:], us, fl & 63))
n = struct.unpack('>I', info[16:20])[0]
blocks = []; q = 20; pos = start; off = 0
for i in range(n):
    u, c, f = struct.unpack('>IIH', info[q:q + 10]); q += 10
    blocks.append((pos, c, off, u, f)); pos += c; off += u
assert pos == len(d) - cs
edits = {}; counts = [0] * len(DATA); tail = b''; longest = max(len(a) for a, _ in DATA) - 1
def put(at, old, new):
    for k in range(len(old)):
        if old[k] != new[k]: edits[at + k] = (old[k], new[k])
for i, (pos, c, off, u, f) in enumerate(blocks):
    b = tail + un(d[pos:pos + c], u, f & 63); base = off - len(tail)
    if b'otkey: ' in b or b'quickly ' in b:
        for k, (old, new) in enumerate(DATA):
            a = b.find(old)
            while a >= 0:
                if a + len(old) > len(tail): put(base + a, old, new); counts[k] += 1
                a = b.find(old, a + 1)
    tail = b[-longest:]
for (old, _), c in zip(DATA, counts): print(c, old[-60:])
assert all(counts)
out = []; q = 20; keep = start; changed = 0; ends = sorted(edits)
with open(dst, 'wb') as w:
    w.write(d[:start])
    for i, (pos, c, off, u, f) in enumerate(blocks):
        mine = [e for e in ends if off <= e < off + u] if ends and ends[0] < off + u and ends[-1] >= off else []
        if mine:
            w.write(d[keep:pos]); keep = pos + c
            b = bytearray(un(d[pos:pos + c], u, f & 63))
            for e in mine: assert b[e - off] == edits[e][0]; b[e - off] = edits[e][1]
            z = pack(bytes(b)); kind = 2
            if len(z) >= u: z = bytes(b); kind = 0
            w.write(z); info[20 + 10 * i:30 + 10 * i] = struct.pack('>IIH', u, len(z), f & ~63 | kind); changed += 1
    w.write(d[keep:len(d) - cs]); z = pack(bytes(info)); w.write(z); total = w.tell()
    w.seek(head); w.write(struct.pack('>QIII', total, len(z), us, fl & ~63 | 2))
print(changed, 'of', n, 'blocks rewritten,', len(edits), 'characters changed, size', len(d), '->', total)
m = open(meta, 'rb').read()
for old, new in META:
    assert m.count(old) == 1, (old, m.count(old)); m = m.replace(old, new)
open(meta2, 'wb').write(m); print('metadata: 1 message changed')
