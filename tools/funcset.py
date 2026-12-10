# funcset.py <samples> <out>: sample the running game and write every guest function seen on the main thread with its hit count.
import subprocess,sys,re,collections
out=subprocess.run([sys.executable,'tools/sample.py',sys.argv[1],'0x1800'],capture_output=True,text=True).stdout
c=collections.Counter()
for l in out.splitlines():
    m=re.match(r'(\d+) (.*)',l)
    if not m or '00132510' not in m.group(2): continue
    for f in set(re.findall(r'\b00[0-9A-F]{6}\b',m.group(2))): c[f]+=int(m.group(1))
open(sys.argv[2],'w').write('\n'.join('%s %d'%kv for kv in sorted(c.items())))
print(len(c),'functions')
