# fetch.py <folder>: downloads the files listed in sources.json. The game's come out of the English Android version of 4.2, by
# asking for only the parts of it that are needed.
import concurrent.futures
import hashlib
import json
import os
import sys
import urllib.request
import zlib

STEP = 8 << 20
folder = sys.argv[1]
sources = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "sources.json")))


def ready(source):
    path = os.path.join(folder, source["path"])
    if not os.path.exists(path):
        return False
    check = hashlib.sha256()
    with open(path, "rb") as f:
        while block := f.read(1 << 20):
            check.update(block)
    return check.hexdigest() == source["sha256"]


def read(url, first, length):
    error = None
    for attempt in range(5):
        try:
            request = urllib.request.Request(url, headers={"Range": f"bytes={first}-{first + length - 1}"})
            with urllib.request.urlopen(request, timeout=60) as r:
                data = r.read()
            if len(data) == length:
                return data
        except OSError as e:
            error = e
    raise SystemExit(f"Download failed: {url}: {error}")


missing = [s for s in sources if not ready(s)]
if missing:
    print(f"Downloading {sum(s['length'] for s in missing) // 10 ** 6} MB")
with concurrent.futures.ThreadPoolExecutor(6) as pool:
    for source in missing:
        path = os.path.join(folder, source["path"])
        os.makedirs(os.path.dirname(path), exist_ok=True)
        parts = [(source["url"], source["offset"] + o, min(STEP, source["length"] - o)) for o in range(0, source["length"], STEP)]
        unpack = zlib.decompressobj(-15) if source["deflate"] else None
        with open(path, "wb") as f:
            for data in pool.map(lambda p: read(*p), parts):
                f.write(unpack.decompress(data) if unpack else data)
            if unpack:
                f.write(unpack.flush())
        if not ready(source):
            raise SystemExit(f"{source['path']} isn't the file this was made for.")
