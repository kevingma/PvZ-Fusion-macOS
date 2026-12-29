# convert_engine.py <libunity.so> <new libunity.so> <work folder>: makes Unity's Android engine safe to run on a Mac.
#
# Android's engine uses the processor's x18 register freely. macOS keeps that register for itself and clears it whenever it
# switches threads, so the engine would crash at random. Each instruction that uses x18 is replaced by a jump to a small piece
# of new code, added at the end of the file, that does the same with a value kept in the thread's own storage instead. This is
# how the Mac port's 4.0.5 engine is converted too.
#
# Made for the engine in PvZ Fusion 4.2: the two jump tables below are at fixed places. On another version it stops with an error.
import os
import re
import struct
import subprocess
import sys

JUMP_TABLES = (0xE741F8, 0xE74274)  # in the UTF-8 decoder; x4 is free at both, x16 and x17 are in use
X18 = re.compile(r"\b([xw])18\b")

src, out, work = sys.argv[1:4]
os.makedirs(work, exist_ok=True)
tool = subprocess.run(["xcrun", "-f", "llvm-objdump"], capture_output=True, text=True, check=True).stdout.strip()
listing = subprocess.run([tool, "-d", "--no-show-raw-insn", src], capture_output=True, text=True, check=True).stdout

data = bytearray(open(src, "rb").read())
table, = struct.unpack("<Q", data[32:40])
count, = struct.unpack("<H", data[56:58])
parts = [list(struct.unpack("<IIQQQQQQ", data[table + 56 * i:table + 56 * i + 56])) for i in range(count)]
loaded = [p for p in parts if p[0] == 1]
new_code = (max(p[3] + p[6] for p in loaded) + 0x3FFF) & ~0x3FFF


def file_offset(address):
    for _, _, offset, start, _, size, _, _ in loaded:
        if start <= address < start + size:
            return address - start + offset
    raise SystemExit(f"{address:#x} is not in the file")


def jump(at, to):
    words = (to - at) >> 2
    assert -(1 << 25) <= words < (1 << 25)
    return 0x14000000 | (words & 0x3FFFFFF)


uses = []
for line in listing.splitlines():
    if not X18.search(line):
        continue
    m = re.match(r"\s*([0-9a-f]+):\s+(.*?)\s*(?://.*)?$", line)
    text = re.sub(r"\s+", " ", m.group(2))
    if re.match(r"(stp|ldp) x18, x19, \[x0, #0x90\]", text):  # where the crash handler saves every register
        continue
    uses.append((int(m.group(1), 16), text))

asm, replaced, pc = [".text"], [], new_code


def word(x):
    asm.append(".long 0x%08x" % (x & 0xFFFFFFFF))


for address, text in uses:
    used = {int(x) for x in re.findall(r"\b[xw](\d+)\b", text)} | ({29} if "x29" in text else set())
    value, base = [r for r in (9, 10, 11, 12, 13, 14, 15) if r not in used][:2]
    start, op = pc, text.split()[0]
    load = [f"stp x{value}, x{base}, [sp, #-0x80]", f"mrs x{base}, TPIDRRO_EL0", f"ldr x{value}, [x{base}, #0x30]"]
    store = f"str x{value}, [x{base}, #0x30]"
    restore = f"ldp x{value}, x{base}, [sp, #-0x80]"
    if op in ("cbz", "cbnz", "tbz", "tbnz"):
        target = int(re.search(r"0x([0-9a-f]+)(?: <.*>)?$", text).group(1), 16)
        test = X18.sub(lambda m: m.group(1) + str(value), re.sub(r", 0x[0-9a-f]+(?: <.*>)?$", "", text))
        asm += load + [test + ", .+12", restore]
        word(jump(start + 20, address + 4))
        asm.append(restore)
        word(jump(start + 28, target))
        pc += 32
    elif op == "br":
        assert address in JUMP_TABLES, f"unknown jump at {address:#x}"
        asm += load + [f"mov x4, x{value}", restore, "br x4"]
        pc += 24
    elif op == "adrp":
        page = int(text.split("0x")[1].split()[0], 16)
        away = (page >> 12) - ((start + 12) >> 12)
        asm += load
        word(0x90000000 | ((away & 3) << 29) | (((away >> 2) & 0x7FFFF) << 5) | value)
        asm += [store, restore]
        word(jump(start + 24, address + 4))
        pc += 28
    else:
        assert "<" not in text and not re.search(r"\[sp.*\]!|\[sp\], ", text), text
        asm += load + [X18.sub(lambda m: m.group(1) + str(value), text), store, restore]
        word(jump(start + 24, address + 4))
        pc += 28
    replaced.append((address, start))

asm_file, object_file = os.path.join(work, "engine.s"), os.path.join(work, "engine.o")
open(asm_file, "w").write("\n".join(asm) + "\n")
subprocess.run(["cc", "-target", "aarch64-linux-gnu", "-march=armv8.2-a", "-c", "-o", object_file, asm_file], check=True)
obj = open(object_file, "rb").read()
sections, = struct.unpack("<Q", obj[40:48])
code = None
for i in range(struct.unpack("<H", obj[60:62])[0]):
    s = struct.unpack("<IIQQQQ", obj[sections + 64 * i:sections + 64 * i + 40])
    if s[1] == 1 and s[2] & 4 and s[5]:
        code = obj[s[4]:s[4] + s[5]]
assert len(code) == pc - new_code, (len(code), pc - new_code)

for address, start in replaced:
    o = file_offset(address)
    data[o:o + 4] = struct.pack("<I", jump(address, start))
data += b"\0" * (-len(data) % 0x4000)
code_offset = len(data)
data += code
data += b"\0" * (-len(data) % 8)
last = max(i for i, p in enumerate(parts) if p[0] == 1)
parts.insert(last + 1, [1, 5, code_offset, new_code, new_code, len(code), len(code), 0x4000])
parts = [p for p in parts if p[0] != 6]
data[32:40] = struct.pack("<Q", len(data))
data[56:58] = struct.pack("<H", len(parts))
data += b"".join(struct.pack("<IIQQQQQQ", *p) for p in parts)
open(out, "wb").write(data)
print(f"converted {len(replaced)} uses of x18")
