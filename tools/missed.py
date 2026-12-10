"""List code pointers (instruction immediates, data dwords) that are not recompiled function entries."""
import re, struct, sys
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
d = open('port/assets/default.xbe', 'rb').read()
funcs = sorted(int(x, 16) for x in re.findall(r'\{0x([0-9A-F]+)u,', open('port/generated/game/x86_func_mapping.cpp').read()))
fset = set(funcs)
base, = struct.unpack_from('<I', d, 0x104)
nsec, sa = struct.unpack_from('<II', d, 0x11C)
secs = []
for i in range(nsec):
    fl, sva, vs, raw, rs, na = struct.unpack_from('<6I', d, sa - base + i * 56)
    secs.append((d[na - base:d.index(b'\0', na - base)].decode(), sva, raw, rs))
CODE = ('.text', 'D3D', 'D3DX', 'XGRPH', 'DSOUND', 'WMADEC', 'XPP')
lo, hi = 0x11000, 0x277548
def iscode(v): return any(n in CODE and sva <= v < sva + rs for n, sva, raw, rs in secs)
def byte(v):
    for n, sva, raw, rs in secs:
        if sva <= v < sva + rs: return d[raw + v - sva]
md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
imm = {}
import bisect
for n, sva, raw, rs in secs:
    if n not in CODE: continue
    sec = d[raw:raw + rs]
    for k, f in enumerate(funcs):
        if not (sva <= f < sva + rs): continue
        end = funcs[k + 1] if k + 1 < len(funcs) and funcs[k + 1] < sva + rs else sva + rs
        for ins in md.disasm(sec[f - sva:end - sva], f):
            if ins.mnemonic in ('mov', 'push'):
                for op in ins.operands:
                    if op.type == 2:
                        v = op.imm & 0xFFFFFFFF
                        if iscode(v) and v not in fset: imm.setdefault(v, ins.address)
data = {}
for n, sva, raw, rs in secs:
    if n in CODE or n.startswith('$$'): continue
    for o in range(0, rs - 3, 4):
        v, = struct.unpack_from('<I', d, raw + o)
        if iscode(v) and v not in fset: data.setdefault(v, sva + o)
def show(tag, m):
    for v in sorted(m):
        i = bisect.bisect(funcs, v) - 1
        prev = ' '.join('%02X' % byte(v - k) for k in (3, 2, 1))
        nxt = ' '.join('%02X' % byte(v + k) for k in range(6))
        print(f"{tag} {v:06X} from {m[v]:06X} in_func {funcs[i]:06X}+{v-funcs[i]:X} prev[{prev}] bytes[{nxt}]")
show('IMM ', imm); show('DATA', data)
print(len(imm), len(data), file=sys.stderr)
