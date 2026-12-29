"""Run packaged 6502 clients up to the OS handoff, with simulated SIO."""
from pathlib import Path
from zipfile import ZipFile
import sys
from py65.devices.mpu6502 import MPU
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from desktop import paths,PAD_APPS

def check(data,app,path=None,bad=False):
    cpu=MPU()
    m=cpu.memory
    pos=2
    pad_entry=None
    while pos<len(data):
        lo=int.from_bytes(data[pos:pos+2],'little')
        if lo==65535:
            pos+=2
            continue
        hi=int.from_bytes(data[pos+2:pos+4],'little')
        pos+=4
        assert lo<=hi and pos+hi-lo+1<=len(data)
        if lo in (0x3800,0x6800):pad_entry=lo
        m[lo:hi+1]=data[pos:pos+hi-lo+1]
        pos+=hi-lo+1
    cpu.pc=m[736]+256*m[737] if path else pad_entry
    m[0x703:0x705]=b'BW'
    m[764]=255
    m[0xd01f]=3
    m[0xe459]=0x60
    cpu.stPushWord(0xbfff)
    cpu.x,cpu.y=55,66
    calls=[]
    for t in range(100000):
        if cpu.pc in (0xe456,0xc000):break
        if t%200==0:m[20]=(m[20]+1)&255
        if cpu.pc==0xe459:
            assert m[768:772]==[109,1,120,64] and m[776:778]==[64,0]
            calls.append(tuple(m[778:780]))
            p=m[772]+256*m[773]
            flag=0 if path and len(calls)==1 else 4
            value=app if path else 12
            m[p:p+64]=[80,68,1,230 if path else 231,0,flag,value,value^(254 if bad else 255)]+[0]*56
            cpu.p&=127
        cpu.step()
    if path:
        assert calls==[(63,238),(0,230)],calls
        if bad or app>len(paths()):
            assert cpu.pc==0xc000
            return
        assert cpu.pc==0xe456 and cpu.x==16 and m[850]==40 and m[858:860]==[4,0]
        p=m[852]+256*m[853]
        assert bytes(m[p:p+len(path)+1])==path.encode()+b'\x9b'
        return cpu
    else:
        assert calls==[(app,231),(0,231)],calls
        assert cpu.pc==0xc000 and (cpu.x,cpu.y)==(55,66) and m[768:780]==[0]*12
        assert cpu.a==m[764]==(255 if bad else 12)

if __name__=='__main__':
    with ZipFile(Path(sys.argv[1])/'picoMIDI-D2.zip') as z:
        desk=z.read('D2/TOOLS/DESK.COM')
        for i,(folder,name) in enumerate(paths(),1):
            binary=z.read(f'D2/{folder}/{name}')
            check(desk,i,f'D2:>{folder}>{name}')
            if name[:-4] in PAD_APPS:
                for bad in (False,True):check(binary,i,bad=bad)
        check(desk,1,'invalid',True)
        check(desk,255,'invalid')
    print('PASS DESK paths, launch rejection and keyboard panel clients',len(paths()),len(PAD_APPS))
