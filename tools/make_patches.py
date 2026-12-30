# make_patches.py <downloads> <app's Resources> <installer's Resources>: writes what turns each downloaded file into the one in the
# app, and the list the installer works from. A patch is a list of steps: copy bytes from the original, then add new ones.
import hashlib
import json
import mmap
import os
import struct
import sys

downloads, app, out = sys.argv[1:4]
PIECE = 1 << 20
sources = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "sources.json")))


def same(a, i, b, j):  # how many bytes match from here
    n = 0
    while i + n < len(a) and j + n < len(b):
        x, y = a[i + n:i + n + PIECE], b[j + n:j + n + PIECE]
        if x == y:
            n += len(x)
            continue
        low, high = 0, min(len(x), len(y))
        while low < high:
            middle = (low + high + 1) // 2
            low, high = (middle, high) if x[:middle] == y[:middle] else (low, middle - 1)
        return n + low
    return n


def meet(a, i, b, j):  # after a difference: the next place where the two run on together
    for ahead in (4, 16, 64, 256, 1024, 4096, 16384, 65536, 131072, 262144):
        probe = a[i + ahead:i + ahead + 32]
        if len(probe) < 32 or probe == bytes(32):
            continue
        if b[j + ahead:j + ahead + 32] == probe:
            return i + ahead, j + ahead
        k = b.find(probe, j, j + (1 << 20)) if ahead >= 256 else -1
        if k >= 0:
            return i + ahead, k
    return len(a), len(b)


def patch(a, b):
    steps, i, j = [], 0, 0
    while j < len(b):
        n = same(a, i, b, j)
        i2, j2 = meet(a, i + n, b, j + n)
        back = 0
        while back < min(i2 - i - n, j2 - j - n) and a[i2 - back - 1] == b[j2 - back - 1]:
            back += 1
        i2, j2 = i2 - back, j2 - back
        steps.append(struct.pack("<QQQ", i, n, j2 - j - n) + b[j + n:j2])
        i, j = i2, j2
    return b"".join(steps)


os.makedirs(os.path.join(out, "patches"), exist_ok=True)
for source in sources:
    with open(os.path.join(downloads, source["path"]), "rb") as f, open(os.path.join(app, source["path"]), "rb") as g:
        a, b = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ), mmap.mmap(g.fileno(), 0, access=mmap.ACCESS_READ)
        source["result"] = hashlib.sha256(b).hexdigest()
        if source["result"] != source["sha256"]:
            source["patch"] = os.path.basename(source["path"]) + ".patch"
            steps = patch(a, b)
            open(os.path.join(out, "patches", source["patch"]), "wb").write(steps)
            print(f"{source['patch']}: {len(steps):,} bytes for {len(b):,}")
json.dump(sources, open(os.path.join(out, "files.json"), "w"), indent=1)
