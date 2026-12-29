# fetch.py <apk url> <folder>: downloads three English text and picture files out of a 670 MB Android build, without the rest of it.
import concurrent.futures
import hashlib
import io
import os
import struct
import sys
import urllib.request
import zipfile
import zlib

WANTED = {
    "assets/bin/Data/data.unity3d": "90fcb8213a26db40bd7478760909730277b919cab8e7724c8f69ff68db442527",
    "assets/bin/Data/Managed/Metadata/global-metadata.dat": "1386bb4faccab6346b5f86ace5c945308c7812f996cb32ebe719c181a10dd476",
    "assets/bin/Data/resources.resource": "bf93bb64f3ec34a9862bf340faa474aaf7dc183873774478f5183af3c379170e",
}
STEP = 8 << 20

url, folder = sys.argv[1:3]


def checksum(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while block := f.read(1 << 20):
            h.update(block)
    return h.hexdigest()


def ready(name):
    path = os.path.join(folder, os.path.basename(name))
    return os.path.exists(path) and checksum(path) == WANTED[name]


missing = [name for name in WANTED if not ready(name)]
if not missing:
    raise SystemExit(0)


def open_range(address, first, last):
    return urllib.request.urlopen(urllib.request.Request(address, headers={"Range": f"bytes={first}-{last}"}), timeout=60)


with open_range(url, 0, 0) as r:
    real, size = r.geturl(), int(r.headers["Content-Range"].split("/")[1])


def read(first, length):
    for attempt in range(5):
        try:
            with open_range(real, first, first + length - 1) as r:
                data = r.read()
            if len(data) == length:
                return data
        except OSError as e:
            error = e
    raise SystemExit(f"download failed at {first}: {error}")


class Remote(io.RawIOBase):  # enough of a file for zipfile to read the list of contents
    at = 0

    def seekable(self): return True
    def readable(self): return True
    def tell(self): return self.at

    def seek(self, offset, whence=0):
        self.at = offset + (0, self.at, size)[whence]
        return self.at

    def read(self, n=-1):
        n = size - self.at if n < 0 else min(n, size - self.at)
        if n <= 0:
            return b""
        data = read(self.at, n)
        self.at += n
        return data


apk = zipfile.ZipFile(Remote())
for name in missing:
    path = os.path.join(folder, os.path.basename(name))
    item = apk.getinfo(name)
    header = read(item.header_offset, 30)
    start = item.header_offset + 30 + sum(struct.unpack("<HH", header[26:30]))
    pieces = [(start + o, min(STEP, item.compress_size - o)) for o in range(0, item.compress_size, STEP)]
    unpack = zlib.decompressobj(-15) if item.compress_type == zipfile.ZIP_DEFLATED else None
    with concurrent.futures.ThreadPoolExecutor(6) as pool, open(path, "wb") as f:
        for data in pool.map(lambda p: read(*p), pieces):
            f.write(unpack.decompress(data) if unpack else data)
        if unpack:
            f.write(unpack.flush())
    if not ready(name):
        raise SystemExit(f"{name} is not the file this was made for")
    print("downloaded:", os.path.basename(name))
