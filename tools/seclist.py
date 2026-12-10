"""usage: seclist.py <xbe> <game.toml> <start_hex> <end_hex> - list function starts in a range with config names"""
import re, struct, sys
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
d = open(sys.argv[1], 'rb').read()
names = {}
for m in re.finditer(r'^(\w+)\s*=\s*0x([0-9A-Fa-f]+)', open(sys.argv[2]).read(), re.M):
    names[int(m.group(2), 16)] = m.group(1)
base, = struct.unpack_from('<I', d, 0x104)
nsec, sec_addr = struct.unpack_from('<II', d, 0x11C)
lo, hi = int(sys.argv[3], 16), int(sys.argv[4], 16)
for i in range(nsec):
    fl, sva, vs, raw, rs, na = struct.unpack_from('<6I', d, sec_addr - base + i * 56)
    if sva <= lo < sva + rs:
        code = d[raw + lo - sva: raw + hi - sva]
md = Cs(CS_ARCH_X86, CS_MODE_32)
start, calls, n = lo, [], 0
for ins in md.disasm(code, lo):
    n += 1
    if ins.mnemonic == 'call' and ins.op_str.startswith('0x'):
        calls.append(ins.op_str[2:].upper())
    if ins.mnemonic in ('ret', 'jmp') and (ins.mnemonic == 'ret'):
        nxt = ins.address + ins.size
        # function ends when next byte begins a new prologue or padding
        b = code[nxt - lo: nxt - lo + 3]
        if b[:1] in (b'\x55', b'\xcc', b'\x8b', b'\x6a', b'\xa1', b'\x56', b'\x53', b'\x83', b'\xff', b'\xe9', b'\x33', b'\xb8', b'\x51') or True:
            pop = ins.op_str or '0'
            print(f"{start:06X} len={nxt-start:<4X} ret {pop:<5} {names.get(start, ''):<40} calls {' '.join(calls)}")
            start, calls = nxt, []
