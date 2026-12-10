"""Sample the running port: for each thread, the guest functions on its host stack.

usage: python sample.py [samples=1] [stack_bytes=0x6000]
Maps host addresses inside Frogger.dll to guest functions through the DLL's __imp__sub_XXXXXXXX exports.
"""
import bisect
import ctypes as C
import ctypes.wintypes as W
import struct
import sys
import time

PDB_DIR = __import__("os").environ.get("FROGGER_BUILD", "build") + "/b"  # the release build folder
k32 = C.WinDLL("kernel32", use_last_error=True)
k32.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
psapi = C.WinDLL("psapi", use_last_error=True)
k32.OpenProcess.restype = W.HANDLE
k32.OpenThread.restype = W.HANDLE
k32.CreateToolhelp32Snapshot.restype = W.HANDLE


class PE32(C.Structure):
    _fields_ = [("dwSize", W.DWORD), ("cntUsage", W.DWORD), ("pid", W.DWORD), ("heap", C.c_void_p), ("mod", W.DWORD),
                ("threads", W.DWORD), ("ppid", W.DWORD), ("pri", W.LONG), ("flags", W.DWORD), ("exe", C.c_wchar * 260)]


class TE32(C.Structure):
    _fields_ = [("dwSize", W.DWORD), ("cntUsage", W.DWORD), ("tid", W.DWORD), ("pid", W.DWORD), ("pri", W.LONG),
                ("delta", W.LONG), ("flags", W.DWORD)]


class ME32(C.Structure):
    _fields_ = [("dwSize", W.DWORD), ("mid", W.DWORD), ("pid", W.DWORD), ("g", W.DWORD), ("p", W.DWORD),
                ("base", C.c_void_p), ("size", W.DWORD), ("h", W.HMODULE), ("name", C.c_wchar * 256),
                ("path", C.c_wchar * 260)]


def snapshot(flags, pid, cls, first, nxt):
    h = k32.CreateToolhelp32Snapshot(flags, pid)
    e = cls()
    e.dwSize = C.sizeof(cls)
    ok = first(h, C.byref(e))
    while ok:
        yield e
        ok = nxt(h, C.byref(e))
    k32.CloseHandle(h)


def exports(path):
    d = open(path, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    opt = pe + 24
    exp_rva = struct.unpack_from("<I", d, opt + 112)[0]
    secs = [struct.unpack_from("<IIII", d, opt + 240 + i * 40 + 8) for i in range(nsec)]  # vsize, va, rsize, raw

    def off(rva):
        for vs, va, rs, raw in secs:
            if va <= rva < va + max(vs, rs):
                return raw + rva - va
        raise ValueError(hex(rva))

    e = off(exp_rva)
    nfunc, nname, afunc, aname, aord = struct.unpack_from("<IIIII", d, e + 20)
    out = []
    for i in range(nname):
        n = off(struct.unpack_from("<I", d, off(aname) + i * 4)[0])
        name = d[n:d.index(b"\0", n)].decode()
        o = struct.unpack_from("<H", d, off(aord) + i * 2)[0]
        rva = struct.unpack_from("<I", d, off(afunc) + o * 4)[0]
        if name.startswith("__imp__sub_"):
            out.append((rva, name[11:]))
    out.sort()
    return out


def main():
    samples = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    depth = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0x6000
    pid = next((p.pid for p in snapshot(2, 0, PE32, k32.Process32FirstW, k32.Process32NextW)
                if p.exe.lower() == "frogger.exe"), None)
    if not pid:
        raise SystemExit("Frogger.exe is not running")
    mods = [(m.name, m.base, m.size, m.path) for m in snapshot(0x18, pid, ME32, k32.Module32FirstW, k32.Module32NextW)]
    name, base, size, path = next(m for m in mods if m[0].lower() == "frogger.dll")
    exp = exports(path)
    rvas = [r for r, _ in exp]
    hp = k32.OpenProcess(0x0410, False, pid)
    tids = [t.tid for t in snapshot(4, 0, TE32, k32.Thread32First, k32.Thread32Next) if t.pid == pid]

    def guest(addr):
        if not (base <= addr < base + size):
            return None
        i = bisect.bisect(rvas, addr - base) - 1
        return exp[i][1] if i >= 0 else None

    dbg = C.WinDLL("dbghelp", use_last_error=True)
    dbg.SymSetOptions(0x2 | 0x4)
    symok = dbg.SymInitializeW(W.HANDLE(hp), C.c_wchar_p(PDB_DIR), True)
    exe = next(m for m in mods if m[0].lower() == "frogger.exe")

    def host(addr):
        if not symok or not (exe[1] <= addr < exe[1] + exe[2]):
            return None
        info = (C.c_ubyte * (88 + 512))()
        struct.pack_into("<I", info, 0, 88)
        struct.pack_into("<I", info, 80, 255)
        disp = C.c_uint64()
        if not dbg.SymFromAddr(W.HANDLE(hp), C.c_uint64(addr), C.byref(disp), info):
            return None
        n = struct.unpack_from("<I", info, 76)[0]
        return bytes(info[84:84 + n]).decode("latin-1")

    def module(addr):
        for n, b, s, _ in mods:
            if b <= addr < b + s:
                return n
        return "?"

    ctx = (C.c_ubyte * 1232)()
    agg = {}
    for s in range(samples):
        print(f"--- sample {s}")
        for tid in tids:
            ht = k32.OpenThread(0x004A, False, tid)
            if not ht:
                continue
            k32.SuspendThread(W.HANDLE(ht))
            buf = (C.c_ubyte * 1232)()
            struct.pack_into("<I", buf, 0x30, 0x100003)  # CONTEXT_AMD64 | CONTROL | INTEGER
            ok = k32.GetThreadContext(W.HANDLE(ht), buf)
            rsp = struct.unpack_from("<Q", buf, 0x98)[0]
            rip = struct.unpack_from("<Q", buf, 0xF8)[0]
            stack = (C.c_ubyte * depth)()
            got = C.c_size_t()
            k32.ReadProcessMemory(W.HANDLE(hp), C.c_void_p(rsp), stack, depth, C.byref(got))
            k32.ResumeThread(W.HANDLE(ht))
            k32.CloseHandle(W.HANDLE(ht))
            chain = []
            g = guest(rip)
            if g:
                chain.append(g + "*")
            for o in range(0, got.value - 7, 8):
                v = struct.unpack_from("<Q", stack, o)[0]
                g = guest(v)
                if not g:
                    h = host(v)
                    g = "[" + h + "]" if h else None
                if g and (not chain or chain[-1].rstrip("*") != g):
                    chain.append(g)
            if chain and samples <= 8:
                print(f"tid {tid:5} rip in {module(rip):<14} guest: {' < '.join(chain[:24])}")
            elif chain:
                key = ' < '.join(c for c in chain[:40] if not c.startswith('[x86_') and 'kernel::' not in c)
                agg[key] = agg.get(key, 0) + 1
        if s + 1 < samples:
            time.sleep(0.7 if samples <= 8 else 0.013)
    for k, v in sorted(agg.items(), key=lambda kv: -kv[1])[:60]:
        print(v, k[:700])


if __name__ == "__main__":
    main()
