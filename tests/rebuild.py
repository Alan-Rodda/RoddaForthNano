"""Run with python tests/rebuild.py /path/to/m328Pdef.inc. Requires avra."""
import sys, tempfile, re, shutil, subprocess
from pathlib import Path
root = Path(__file__).resolve().parents[1]
def image(p):
    d={}
    for line in p.read_text().splitlines():
        r=bytes.fromhex(line[1:])
        assert sum(r)%256==0
        if r[3]==0:
            a=int.from_bytes(r[1:3],'big')
            d.update(enumerate(r[4:-1],a))
    return d
with tempfile.TemporaryDirectory() as tmp:
    wd=Path(tmp)
    shutil.copyfile(sys.argv[1],wd/'m328pdef.inc')
    macros={}
    for p in sorted(root.glob('[01]*.inc')):
        s=p.read_text()
        for m in ['MakeDef','RuntimeName']:
            if p.name.startswith('00'):
                a=s.index('.macro '+m)
                b=s.index('.endmacro',a)+9
                macros[m]=s[a:b].split('\n',1)[1].split('.endmacro')[0]
                s=s[:a]+s[b:]
            else:
                def expand(x):
                    return macros[m].replace('STRLEN(@0)',str(len(x[1])-2)).replace('@0',x[1])
                s=re.sub(r'^\s*'+m+r'\s+("[^"]*")',expand,s,flags=re.M)
        (wd/p.name).write_text(s)
    for src,expected in [('main.asm','RoddaForthNano.hex'),('boot/gate.asm','boot/gate.hex')]:
        name=Path(src).name
        shutil.copyfile(root/src,wd/name)
        subprocess.run(['avra',name],cwd=wd,check=True)
        if image((wd/name).with_suffix('.hex'))!=image(root/expected):
            raise ValueError('Build differs from '+expected)
        print('Verified',expected)
