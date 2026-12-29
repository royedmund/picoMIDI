"""Build DESK with a local path allowlist from the SDK catalogue."""
from pathlib import Path
import re,subprocess,tempfile
root=Path(__file__).resolve().parents[1]
def paths():
    result=[]
    for row in (root/'sdk/apps.def').read_text().splitlines():
        if row.startswith('//'):continue
        m=re.fullmatch(r'APP\((\d+),([0-4]),([A-Z]+),([A-Z0-9]{1,8}),"[^"]+"\)',row)
        if not m or int(m[1])!=len(result)+1:raise ValueError(row)
        result.append((m[3],m[4]+'.COM'))
    assert len(set(result))==len(result)<255
    return result

def build(out):
    apps=paths()
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        lines=[f'APP_COUNT = {len(apps)}']
        for label,op in [('pathlo','<'),('pathhi','>')]:
            lines.append(label+':')
            lines.extend(f' .byte {op}cmd{i}' for i in range(len(apps)))
        lines.extend(f'cmd{i}: .byte "D2:>{folder}>{name}",$9b' for i,(folder,name) in enumerate(apps))
        (tmp/'paths.inc').write_text('\n'.join(lines)+'\n')
        obj=tmp/'desk.o'
        subprocess.run(['ca65','-I',root/'sdk','-I',tmp,root/'atari/DESK.s','-o',obj],check=True)
        subprocess.run(['ld65','-t','none','-o',out/'DESK.COM',obj],check=True)
if __name__=='__main__':
    import sys
    build(Path(sys.argv[1]))

# Only instrument the known foreground keyboard read sites of the pinned
# application builds. Never scan arbitrary user programs or modify a disk.
# File offsets in the pinned XEX binaries. A changed layout needs review.
PAD_SITES={'ANSI80': [204, 486],
 'RMTMIDI': [131],
 'AXIOM': [415],
 'AXREC': [473],
 'AXSTUDIO': [521, 4061],
 'CHORDTUT': [220],
 'FTP': [191, 505],
 'GAIADIAG': [1297],
 'GAIADUMP': [2670],
 'GAIAEDIT': [4304],
 'GAIALIB': [4546],
 'GAIASTUD': [4546],
 'GAIAVIEW': [3967],
 'IPCONFIG': [191],
 'MIDIDEV': [688],
 'MIDIDRUM': [842, 2292],
 'MIDIMON': [415],
 'MIDISFX': [653],
 'MIDISONG': [636],
 'MIDISYN': [4596],
 'PIANO': [415],
 'PIANOTUT': [169],
 'PICOBUS': [433],
 'PING': [191, 492],
 'SDCHECK': [204],
 'SONGTUT': [220],
 'TELNET': [207, 400],
 'TERM80': [204, 486],
 'VGA8DIAG': [1109],
 'VGAGM': [30, 366, 1083],
 'VGAMULTI': [514],
 'VT200': [204, 486],
 'WIFI': [191]}
PAD_APPS=set(PAD_SITES)

def attach(folder,name,data):
    stem=name.split('.')[0]
    if stem not in PAD_APPS:return data
    app=paths().index((folder,name))+1
    base=0x6800 if stem in ('GAIALIB','GAIASTUD','MIDISYN') else 0x3800
    code=bytearray(data)
    sites=[]
    pos=2
    while pos<len(code):
        addr=int.from_bytes(code[pos:pos+2],'little')
        if addr==65535:pos+=2;continue
        end=int.from_bytes(code[pos+2:pos+4],'little')
        pos+=4
        limit=pos+end-addr+1
        if end<addr or limit>len(code) or (addr<base+512 and end>=base):
            raise ValueError(name)
        match=rb'\xad\xfc\x02(?:\xc9\xff[\xf0\xd0]|[\x48\xaa]\xa9\xff)'
        if stem in ('GAIADIAG','GAIADUMP'):match=rb'\xad\xfc\x02\xc9\x1c\xf0.\xc9\x0c'
        if stem=='PICOBUS':match=rb'\xad\xfc\x02\xc9\x1c\xd0\x03\x4c'
        for m in re.finditer(match,code[pos:limit],re.S):
            at=pos+m.start()
            code[at:at+3]=bytes([32,0,base>>8])
            sites.append(at)
        pos=limit
    if sites!=PAD_SITES[stem]:raise ValueError("Review CH polling sites in "+name)
    with tempfile.TemporaryDirectory() as d:
        obj=Path(d)/'pad.o'
        buf=Path(d)/'pad.bin'
        subprocess.run(['ca65','-I',root/'sdk','-D',f'APP_ID={app}','-D',f'PAD_ADDR={base}',root/'sdk/pad.s','-o',obj],check=True)
        subprocess.run(['ld65','-t','none','-o',buf,obj],check=True)
        pad=buf.read_bytes()
    # Keep first segment and original RUN address. BW-DOS reads all segments
    # before calling RUN. Explicit INIT routines precede the main event loop.
    return bytes(code)+base.to_bytes(2,'little')+(base-1+len(pad)).to_bytes(2,'little')+pad

def tracker(data):
    """Bridge the reviewed offline editor to the SDK without moving cell RAM."""
    import hashlib
    if hashlib.sha256(data).hexdigest()!='7990b7db2dc7f6757d67332549d7c51f69cc9c7afd2e350b0aa2b159cf7a768c':
        raise ValueError("Review RMT editor layout and keyboard site")
    data=bytearray(attach('MUSIC','RMTMIDI.COM',data))
    assert data[131:134]==bytes.fromhex('200038')
    data[131:134]=bytes.fromhex('200050')
    old=bytes(ord(c)-32 for c in 'OFFLINE')
    assert data.count(old)==1
    data=data.replace(old,bytes(ord(c)-32 for c in 'RET PLY'))
    with tempfile.TemporaryDirectory() as d:
        obj=Path(d)/'clip.o'
        buf=Path(d)/'clip.bin'
        subprocess.run(['ca65','-I',root/'sdk',root/'atari/rmt_clip.s','-o',obj],check=True)
        subprocess.run(['ld65','-t','none','-o',buf,obj],check=True)
        code=buf.read_bytes()
    return bytes(data)+b'\x00\x50'+(0x4fff+len(code)).to_bytes(2,'little')+code
