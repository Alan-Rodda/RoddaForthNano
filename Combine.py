"""Combine independent app and boot images for ISP. Standard Python only."""
from pathlib import Path
root = Path(__file__).resolve().parent
def records(name, lo, hi):
    previous = lo
    for line in (root / name).read_text().splitlines():
        if not line.startswith(':'): raise ValueError(name)
        r = bytes.fromhex(line[1:])
        if len(r) != r[0]+5 or sum(r)%256: raise ValueError('Bad record '+line)
        if r[3] in (1,3,5): continue
        if r[3] in (2,4) and r[4:6]==bytes(2): continue
        if r[3]: raise ValueError('Unsupported addressing')
        address = int.from_bytes(r[1:3],'big')
        if not previous <= address < hi or address + r[0] > hi:
            raise ValueError('Range or ordering error '+line)
        previous = address + r[0]
        yield line
app = list(records('RoddaForthNano.hex',0,0x4800))
gate = list(records('boot/gate.hex',0x7800,0x7e00))
opt = list(records('boot/optiboot_atmega328.hex',0x7e00,0x8000))
if not (app[0][3:7]=='0000' and gate[0][3:7]=='7800' and opt[0][3:7]=='7E00'):
    raise ValueError('Unexpected entry point')
(root/'ISP'/'Nano05-ISP-ONLY.hex').write_text('\n'.join(app+gate+opt+[':00000001FF','']))
