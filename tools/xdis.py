"""usage: dis.py <xbe> <va_hex> <len_hex>  - disassemble guest code"""
import struct, sys
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
d = open(sys.argv[1], 'rb').read()
base, = struct.unpack_from('<I', d, 0x104)
nsec, sec_addr = struct.unpack_from('<II', d, 0x11C)
va, ln = int(sys.argv[2], 16), int(sys.argv[3], 16)
for i in range(nsec):
    fl, sva, vs, raw, rs, na = struct.unpack_from('<6I', d, sec_addr - base + i * 56)
    if sva <= va < sva + rs:
        code = d[raw + va - sva: raw + va - sva + ln]
        for ins in Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va):
            print(f"{ins.address:08X}  {ins.mnemonic} {ins.op_str}")
