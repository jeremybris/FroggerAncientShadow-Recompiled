# findfn.py: list functions whose instructions use all of the given memory displacements (hex), optional mnemonic filter.
# usage: findfn.py 68,6c,70,74 [mnemonic-substring] [maxlen-hex]
import sys,re,glob,capstone,capstone.x86 as x
d=open('port/assets/default.xbe','rb').read()
starts=set()
for f in glob.glob('port/generated/game/*.h')+glob.glob('port/generated/game/*.cpp'):
    for m in re.finditer(r'\bsub_([0-9A-F]{8})\b',open(f,errors='ignore').read()): starts.add(int(m.group(1),16))
starts=sorted(s for s in starts if 0x11000<=s<0x204948)
want=set(int(v,16) for v in sys.argv[1].split(',')); mn=sys.argv[2] if len(sys.argv)>2 else ''; mx=int(sys.argv[3],16) if len(sys.argv)>3 else 0x400
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32); md.detail=True
for i,s in enumerate(starts):
    e=starts[i+1] if i+1<len(starts) else s+0x100
    if e-s>mx: continue
    seen=set(); ok=not mn
    for ins in md.disasm(d[0x1000+s-0x11000:0x1000+e-0x11000],s):
        if mn and mn in ins.mnemonic: ok=True
        for op in ins.operands:
            if op.type==x.X86_OP_MEM and op.mem.base and op.mem.base not in (x.X86_REG_ESP,x.X86_REG_EBP): seen.add(op.mem.disp)
    if ok and want<=seen: print('%08X len %X'%(s,e-s))
