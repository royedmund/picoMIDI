"""Exercise the actual COM binaries with stubbed OS entry points."""
from py65.devices.mpu6502 import MPU
from pathlib import Path
import sys

def load(name):
    cpu=MPU()
    mem=cpu.memory
    data=(Path(sys.argv[1])/(name+'.COM')).read_bytes()
    assert data[:2]==b'\xff\xff'
    pos=2
    while pos<len(data):
        lo=int.from_bytes(data[pos:pos+2],'little')
        hi=int.from_bytes(data[pos+2:pos+4],'little')
        pos+=4
        assert lo<=hi and pos+hi-lo+1<=len(data)
        mem[lo:hi+1]=data[pos:pos+hi-lo+1]
        pos+=hi-lo+1
    cpu.pc=mem[736]+256*mem[737]
    assert cpu.pc==0x4800
    mem[88:90]=[0,0x80]
    mem[0xe459]=mem[0xe456]=0x60
    return cpu,mem

def panel_case(name,service,fail=None):
    cpu,m=load(name)
    cpu.stPushWord(0xbfff)
    m[764]=255
    m[0xe424:0xe426]=[255,207]
    m[0xd000]=0x60
    regs=[0x22f,0x230,0x231,0x2f4,0x2f3,0x26f,0x2c5,0x2c6,0x2c8]
    for i,r in enumerate(regs):m[r]=42+i
    m[0x8000:0x83c0]=[91]*960
    def wait(pc):
        for t in range(80000):
            if cpu.pc==pc:return
            if t%200==0:m[20]=(m[20]+1)&255
            if cpu.pc==0xd000:
                cpu.a=m[764]
                m[764]=255
            cpu.step()
        raise AssertionError(hex(cpu.pc))
    toggle=0
    def send(key,y,flags,keyboard=255):
        wait(0xe459)
        assert m[768:772]==[109,1,120,64]
        nonlocal toggle
        toggle^=8
        assert m[776:780]==[64,0,key,service|toggle]
        p=m[772]+256*m[773]
        m[p:p+64]=[80,68,1,service,y,flags,0,0]+[161]*40+[i%9 for i in range(16)]
        m[764]=keyboard
        cpu.p&=127
        if fail and key==86:
            if fail=='sio':cpu.p|=128
            if fail=='row':m[p+4]=24
            if fail=='service':m[p+3]=0
        cpu.step()
    send(63,4,int(service>=225),118)
    wait(0xe459)
    assert m[0x230:0x232]==[192,99] and m[0x22f]==34
    assert m[0x63c0:0x63e0]==[112]*3+[66,0,96]+[2]*23+[65,192,99]
    assert m[0x60a0:0x60c0]==[161]*32
    for i in range(16):
        a=0x60c0+i*40
        n=i%9
        assert m[a:a+8]==([128]*n+[0]*(8-n) if service>=225 else [161 if not i else 0]*8)
    send(86,20,0,27)
    if not fail:
        send(27,0,2)
        send(27,0,4)
    wait(0xc000)
    assert [m[r] for r in regs]==list(range(42,51))
    assert m[88:90]==[0,128] and m[0x8000:0x83c0]==[91]*960

for reason in (None,'sio','row','service'):
    panel_case("MIDITRAK",240,reason)
    panel_case("AXFB01",241,reason)
    for service,name in enumerate(('MIDIEDIT','MIDIBEAT','MIDILIVE','VGAGUI'),226):
        panel_case(name,service,reason)
print('PASS six clients, display list, activity, exit, service, row and link errors')
