"""Run the factory BW-DOS 1.5 D: handler from DESK's IOCB to each RUN address.
OS CIO dispatch, SIO and the display are simulated. Reject any write request.
Run from the staged XEGS tree with the release directory as the argument.
"""
from pathlib import Path
import sys
from zipfile import ZipFile
from test_gui_clients import check, paths, MPU
sys.path.insert(0,str(Path.cwd()/'PICO/tools'))
import picohd_v003 as hd

def segments(data):
    i=0
    while i<len(data):
        lo=int.from_bytes(data[i:i+2],'little')
        i+=2
        if lo==65535:continue
        hi=int.from_bytes(data[i:i+2],'little')
        i+=2
        assert hi>=lo and hi-lo+1<=len(data)-i
        yield lo,data[i:i+hi-lo+1]
        i+=hi-lo+1

def word(m,i):
    return m[i]+256*m[i+1]

def run(cpu,end,d2):
    m=cpu.memory
    for _ in range(1500000):
        if cpu.pc==end:return
        if cpu.pc==0xe456:  # kernel startup banner
            assert d2 is None
            cpu.y=1
            cpu.p&=0x7d
        elif cpu.pc==0xe459:
            assert d2 and m[768:771]==[49,2,82], ('unexpected SIO',m[768:772])
            data=d2.sector(word(m,778))
            p=word(m,772)
            assert len(data)==word(m,776)
            m[p:p+len(data)]=data
            cpu.y=m[771]=1
            cpu.p&=0x7d
        else:
            assert 0<cpu.pc<0xc000,hex(cpu.pc)
        cpu.step()
    raise AssertionError(('loader timeout',hex(cpu.pc)))

def boot(kernel):
    cpu=MPU()
    m=cpu.memory
    for lo,data in segments(kernel):
        m[lo:lo+len(data)]=data
    m[0x31a]=ord('E')
    m[0x6a]=192
    m[0x350]=255
    m[0xe456]=m[0xe459]=96
    cpu.pc=word(m,736)
    # Stop after the BW-DOS self-loader installs the resident kernel.
    for _ in range(300000):
        if cpu.pc<0x2200:break
        cpu.step()
    assert bytes(m[0x703:0x706])==b'BW\x15'
    run(cpu,word(m,0x727),None)
    assert word(m,10)==0x726
    return m

def main(out):
    parts=hd.split((out/'PICOHD.IMG').read_bytes())
    resident=boot(hd.contents(hd.volume(parts[0],0),['DOS'])['XBW15.DOS'])
    d2=hd.volume(parts[1],1)
    desk=hd.contents(d2,['TOOLS'])['DESK.COM']
    with ZipFile(out/'picoMIDI-D2.zip') as z:
        for i,(folder,name) in enumerate(paths(),1):
            cpu=check(desk,i,f'D2:>{folder}>{name}')
            m=cpu.memory
            # Combine the actual IOCB, code and stack with resident BW-DOS.
            request=m[0x350:0x360]
            m[:256]=resident[:256]
            m[0x200:0x2200]=resident[0x200:0x2200]
            m[0x350:0x360]=request
            m[32:48]=request
            m[32:34]=[3,2]
            cpu.pc=word(m,0x7d5)+1  # DTABLE special vector
            cpu.y=40
            chunks=list(segments(z.read(f'D2/{folder}/{name}')))
            entry=chunks[0][0]
            for lo,b in chunks:
                if lo==736:entry=word(b,0)
            run(cpu,entry,d2)
            assert word(m,736)==entry,name
            for lo,b in chunks:
                if lo>=0x2000:assert bytes(m[lo:lo+len(b)])==b,name
    print('PASS BW-DOS 1.5 read-only DESK loads through RUN entry',len(paths()))

if __name__=='__main__':main(Path(sys.argv[1]))
