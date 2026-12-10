"""Dump XBE header, sections, library versions and kernel imports."""
import struct
import sys

ENTRY_KEYS = {"retail": 0xA8FC57AB, "debug": 0x94859D4B}
THUNK_KEYS = {"retail": 0x5B6D40B6, "debug": 0xEFB1F152}


def main():
    d = open(sys.argv[1], "rb").read()
    assert d[:4] == b"XBEH"
    (base, hdr_size, img_size, img_hdr_size, timedate, cert_addr, nsec, sec_addr,
     init_flags, entry, tls_addr, stack_commit, heap_res, heap_commit, pe_base,
     pe_size, pe_csum, pe_time, dbg_path, dbg_file, dbg_ufile, thunk, nonkern_imp,
     nlibs, libs_addr, klib, xapilib, logo_addr, logo_size) = struct.unpack_from("<29I", d, 0x104)
    print(f"base=0x{base:X} image_size=0x{img_size:X} sections={nsec} init_flags=0x{init_flags:X}")
    for kind in ("retail", "debug"):
        e, t = entry ^ ENTRY_KEYS[kind], thunk ^ THUNK_KEYS[kind]
        if base <= e < base + img_size and base <= t < base + img_size:
            print(f"build={kind} entry=0x{e:X} kernel_thunk=0x{t:X}")
            thunk_va = t
    print(f"tls_dir=0x{tls_addr:X} stack_commit=0x{stack_commit:X} heap_reserve=0x{heap_res:X} pe_base=0x{pe_base:X}")

    def cstr(va):
        o = va - base
        return d[o:d.index(b"\0", o)].decode("latin-1")

    c = cert_addr - base
    title_id, = struct.unpack_from("<I", d, c + 8)
    title = d[c + 12:c + 92].decode("utf-16-le").rstrip("\0")
    region, = struct.unpack_from("<I", d, c + 0xA0)
    print(f"title='{title}' title_id=0x{title_id:08X} region=0x{region:X}")
    if dbg_path:
        print("debug path:", cstr(dbg_path))

    secs = []
    print("\nsections:")
    for i in range(nsec):
        o = sec_addr - base + i * 56
        flags, va, vsize, raw, rsize, name_addr = struct.unpack_from("<6I", d, o)
        name = cstr(name_addr)
        secs.append((name, va, vsize, raw, rsize, flags))
        fl = "".join(ch for bit, ch in ((1, "W"), (2, "P"), (4, "X"), (8, "I")) if flags & bit)
        print(f"  {name:<12} va=0x{va:08X} vsize=0x{vsize:07X} raw=0x{raw:07X} rsize=0x{rsize:07X} {fl}")

    print("\nlibraries:")
    for i in range(nlibs):
        o = libs_addr - base + i * 16
        name = d[o:o + 8].rstrip(b"\0").decode()
        major, minor, build, flags = struct.unpack_from("<4H", d, o + 8)
        print(f"  {name:<9} {major}.{minor}.{build} qfe={flags & 0x1FFF} approved={(flags >> 13) & 3}")

    def va2off(va):
        for name, sva, vsize, raw, rsize, _ in secs:
            if sva <= va < sva + rsize:
                return raw + va - sva
        return va - base

    o = va2off(thunk_va)
    ords = []
    while True:
        v, = struct.unpack_from("<I", d, o)
        if not v:
            break
        ords.append(v & 0x7FFFFFFF)
        o += 4
    print(f"\nkernel imports ({len(ords)}):", " ".join(map(str, ords)))


if __name__ == "__main__":
    main()
