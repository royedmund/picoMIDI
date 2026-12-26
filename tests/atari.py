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

def run(cpu,end,limit=150000):
    m=cpu.memory
    rows=[]
    for _ in range(limit):
        if cpu.pc==end:return rows
        if cpu.pc==0xe459:
            assert m[768:770]==[109,1] and m[776:778]==[40,0]
            ptr=m[772]+256*m[773]
            if m[770]==121:
                assert m[771]==128 and ptr==0x8000+40*m[778]
                rows.append(m[778])
            else:
                assert m[770:772]==[120,64]
                rows.append(m[779])
                m[ptr:ptr+40]=[65]*40
                if len(rows)==24:return rows
            cpu.p&=127
        cpu.step()
    raise RuntimeError(hex(cpu.pc))

cpu,m=load('MIRROR')
m[0x2e8]=0x25
m[0x31a:0x31d]=[69,0,0xe4]
m[0xe404:0xe406]=[255,0xca]
cpu.stPushWord(0xbfff)
run(cpu,0xc000)
assert m[0x2e8]==0x2a
table=m[795]+256*m[796]
def get():
    cpu.pc=m[table+4]+256*m[table+5]+1
    return run(cpu,0xcb00)
assert get()==list(range(24))
assert get()==[]
m[0x8000+82]=7
assert get()==[2]
cpu,m=load('PICOMIDI')
m[764]=255
assert run(cpu,0xffff)==list(range(24))
assert m[0x8000:0x8000+920]==[33]*920
cpu,m=load('DINLINK')
cpu.stPushWord(0xbfff)
assert run(cpu,0xc000)==[128] and m[778]==84
print('PASS: BW-DOS COM entry points, E: chaining, changed rows, player and THRU')
