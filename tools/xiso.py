"""Minimal XDVDFS (Xbox disc image) lister/extractor.

usage: python xiso.py list <iso>
       python xiso.py extract <iso> <outdir> [name-substring-filter]
"""
import os
import struct
import sys

SECTOR = 2048
MAGIC = b"MICROSOFT*XBOX*MEDIA"
# game-partition offsets: plain xiso, redump full dump (XGD1), XGD2, XGD3
OFFSETS = (0, 0x18300000, 0xFD90000, 0x2080000)


def find_base(f):
    for base in OFFSETS:
        f.seek(base + 32 * SECTOR)
        if f.read(20) == MAGIC:
            return base
    raise SystemExit("no XDVDFS volume descriptor found")


def walk(f, base, dir_sector, dir_size, prefix=""):
    if dir_size == 0:
        return
    f.seek(base + dir_sector * SECTOR)
    data = f.read(dir_size)
    stack = [0]
    seen = set()
    while stack:
        off = stack.pop()
        if off in seen or off + 14 > len(data):
            continue
        seen.add(off)
        left, right, sector, size, attr, nlen = struct.unpack_from("<HHIIBB", data, off)
        if left == 0xFFFF:
            continue
        name = data[off + 14:off + 14 + nlen].decode("latin-1")
        if left:
            stack.append(left * 4)
        if right:
            stack.append(right * 4)
        path = prefix + name
        if attr & 0x10:
            yield path + "/", None, 0
            yield from walk(f, base, sector, size, path + "/")
        else:
            yield path, sector, size


def main():
    cmd, iso = sys.argv[1], sys.argv[2]
    with open(iso, "rb") as f:
        base = find_base(f)
        f.seek(base + 32 * SECTOR + 20)
        root_sector, root_size = struct.unpack("<II", f.read(8))
        entries = sorted(walk(f, base, root_sector, root_size))
        if cmd == "list":
            print(f"# partition base 0x{base:X}")
            total = 0
            for path, sector, size in entries:
                total += size
                print(f"{size:>12}  {path}")
            print(f"# {len(entries)} entries, {total} bytes")
            return
        out = sys.argv[3]
        flt = sys.argv[4].lower() if len(sys.argv) > 4 else None
        for path, sector, size in entries:
            if flt and flt not in path.lower():
                continue
            dest = os.path.join(out, *path.rstrip("/").split("/"))
            if sector is None:
                os.makedirs(dest, exist_ok=True)
                continue
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            f.seek(base + sector * SECTOR)
            remaining = size
            with open(dest, "wb") as o:
                while remaining:
                    chunk = f.read(min(remaining, 1 << 22))
                    if not chunk:
                        raise SystemExit(f"short read in {path}")
                    o.write(chunk)
                    remaining -= len(chunk)
            print(f"extracted {path} ({size})")


if __name__ == "__main__":
    main()
