"""Audit the final kit independently of the source emitter checks."""
from pathlib import Path
from zipfile import ZipFile
from py65.devices.mpu6502 import MPU
from desk_load import segments,word
from desktop import paths,PAD_APPS
import sys,re

def diagnostic(data,minor,patch):
    cpu=MPU()
    m=cpu.memory
    for a,b in segments(data):m[a:a+len(b)]=b
    cpu.pc=word(m,736)
    cpu.stPushWord(0xbfff)
    m[0xe459]=96
    m[0xd01f]=7
    m[0x22f]=34
    calls=[]
    for i in range(200000):
        if cpu.pc==0xc000:break
        if i%80==0:m[20]=(m[20]+1)&255
        if cpu.pc==0xe459:
            assert m[768:770]==[109,1] and m[771]==64
            p=word(m,772)
            calls.append((m[770],m[778]))
            b={73:b'MIDI'+bytes([0,minor,255,patch]),115:b'RT1!',113:b'WF1\1\0\0\0V'}[m[770]]
            n=word(m,776)
            m[p:p+n]=b.ljust(n,b'\0')
            m[771]=1
            cpu.p&=127
            m[764]=28
        cpu.step()
    assert cpu.pc==0xc000 and m[0x22f]==34,(calls,hex(cpu.pc))
    return calls

def audit(z):
    expected={'D2/'+folder+'/'+name for folder,name in paths()}|{'D2/TOOLS/DESK.COM'}
    assert {n for n in z.namelist() if n.endswith('.COM')}==expected
    sites=0
    for path in sorted(expected):
        b=z.read(path)
        name=Path(path).stem
        calls=0
        for lo,data in segments(b):
            assert bytes.fromhex('4c59e4') not in data,path
            for match in re.finditer(bytes.fromhex('2059e4'),data):
                assert data[match.end()]==216,(path,lo+match.start())
                if lo not in (0x3800,0x6800):calls+=1
        # The compatibility pad alone never qualifies as app transport.
        assert bool(calls)==(name not in ('DARK','REBOOT')),(name,calls)
        sites+=calls
    diag=z.read('D2/VGA/VGA8DIAG.COM')
    assert diagnostic(diag,9,16)==[(73,0),(115,0),(113,30),(113,2)]
    assert diagnostic(diag,7,43)==[(73,0)]
    print('PASS',len(expected),'COM programs,',sites,'application SIO sites,',len(PAD_APPS),'pads, VGA8 version and cleanup')

if __name__=='__main__':
    with ZipFile(Path(sys.argv[1])/'picoMIDI-D2.zip') as z:audit(z)
