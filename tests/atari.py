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
            if m[779]==0xa1:
                assert m[776:779]==[64,0,63]
                cpu.p|=128
                cpu.step()
                continue
            assert m[768:770]==[109,1] and m[776:778]==[40,0]
            ptr=m[772]+256*m[773]
            assert m[770:772]==[120,64]
            rows.append(m[779])
            m[ptr:ptr+40]=([33] if m[779]>=192 else [65])*40
            if len(rows)==24:return rows
            cpu.p&=127
        cpu.step()
    raise RuntimeError(hex(cpu.pc))

release=Path(sys.argv[1])
image=(release/'PICOHD.IMG').read_bytes()
assert not (release/'MIRROR.COM').exists()
assert b'MIRROR' not in image.upper()
assert b'TIMESYNC\x9bDARK\x9b\x00' in image
print('PASS: clean BW-DOS startup and no MIRROR program')
cpu,m=load('PICOMIDI')
m[764]=255
assert run(cpu,0xffff)==list(range(24))
assert m[0x8000:0x8000+920]==[33]*920
cpu,m=load('DINLINK')
cpu.stPushWord(0xbfff)
assert run(cpu,0xc000)==[128] and m[778]==84
print('PASS: BW-DOS COM entry points, player and THRU')
# Pin the SDK-built tree-random multi client rather than the GM row protocol.
import hashlib, json
classic=(release/'VGAMULTI.COM').read_bytes()
digest=hashlib.sha256(classic).hexdigest()
assert digest==('5cfd7b6c45ed502d7e532b3a95c87f68fcd385311f8f699f65f76f7121de9080' if (release/'DESK.COM').exists() else '90191a082e3faf253b5e8fca659c2332424a4378d75ad6a45b4b1d7a6094ec2f')
assert json.loads((release/'MANIFEST.json').read_text())['D2']['MUSIC>VGAMULTI.COM']==digest
print('PASS: SDK VGAMULTI client and D2 manifest')
# Inspect both ATASCII and ANTIC screen strings, including D2-only clients.
for text in (b'USB READY',b'USB HOST',b'CHECK USB',b'USB MIDI',b'FOR USB',b'USB /',b'USB ERROR',b'USB  00'):
    assert text not in image and bytes(x-32 for x in text) not in image, text
assert bytes.fromhex('c944d01fad0160c949d018ad0260c94ed011ad0360c921') in image
print('PASS: DIN client status checks and display labels')

# Drive the real keyboard vector and SIO, with all channels in one reply.
cpu,m=load('VGAGM')
m[764]=255
m[0xe424:0xe426]=[255,191]
m[0xc000]=0x60
def until(pc):
    for _ in range(40000):
        if cpu.pc==pc:return
        cpu.step()
    raise AssertionError(hex(cpu.pc))

def reject_panel():
    until(0xe459)
    assert m[776:780]==[64,0,63,225]
    cpu.p|=128
    cpu.step()
reject_panel()

def snapshot(command,levels,key=None):
    if key is not None:
        m[764]=key
        until(0xc000)
        cpu.a=key
        m[764]=255
    until(0xe459)
    assert m[768:772]==[109,1,120,64]
    assert m[776:780]==[40,0,command,224]
    ptr=m[772]+256*m[773]
    m[ptr:ptr+40]=[86,85]+levels+[0]*22
    cpu.p&=127
    cpu.step()
    for _ in range(40000):
        if m[cpu.pc:cpu.pc+3]==[0xad,0xfc,2]:break
        cpu.step()
    else:raise AssertionError("keyboard poll")
    for i,h in enumerate(levels):
        x=0x8000+2+2*i+i//4
        assert m[x:x+880:40]==[0]*(22-h)+[128]*h
        assert m[x+880:x+882]==[ord(c)-32 for c in '%02d'%(i+1)]
m[0x8000:0x8000+960]=[0]*960
snapshot(63,[22]*16)
snapshot(127,list(range(16)),127)
snapshot(86,[0]*16,ord('v'))
for c in [45,61,43,42,32,155]:snapshot(c,[1]*16,c)
snapshot(0,[0]*16)
print('PASS: VGAGM keyboard forwarding and 16 local meters per SIO read')

# Reject the snapshot exactly as the 0.9.6 AUX2 range check does.
cpu,m=load('VGAGM')
m[764]=255
reject_panel()
until(0xe459)
assert m[778:780]==[63,224] and (m[779]&63)>=24
cpu.y=139
cpu.p|=128
cpu.step()
until(0xe459)
assert m[778:780]==[63,192]
m[0xe424:0xe426]=[255,191]
m[0xc000]=0x60
def until(pc):
    for _ in range(40000):
        if cpu.pc==pc:return
        cpu.step()
    raise AssertionError(hex(cpu.pc))
def screen(row):
    return m[0x8000+40*row:0x8000+40*(row+1)]
def native(text):
    return [ord(c)-32 for c in text.ljust(40)]
def entry(item,selected):
    cells=native(('>' if selected else ' ')+'       FILE%03d.MID'%item)
    return [x|128 for x in cells] if selected else cells
def reply(item,key=0,channels=False):
    if key:
        m[764]=key
        until(0xc000)
        cpu.a=key
        m[764]=255
    until(0xe459)
    row=m[779]-192
    assert 0<=row<24
    assert m[778]==key or (m[778]==63 and not key)
    ptr=m[772]+256*m[773]
    cells=[0]*40
    if channels:cells=native(' CH  INSTRUMENT')
    elif row==2:cells=native(' DIR 00    MID 64    ITEM %03d/064'%item)
    elif 3<=row<=16 and item:
        n=(item-1)//14*14+row-2
        if n<=64:cells=entry(n,n==item)
    m[ptr:ptr+40]=cells
    cpu.p&=127
    cpu.step()
    return row

# Stop at keyboard poll, after the response is painted.
def painted():
    for _ in range(40000):
        if m[cpu.pc:cpu.pc+3]==[0xad,0xfc,2]:return
        cpu.step()
    raise AssertionError('poll')
for i in range(24):assert reply(1)==i
for i in range(2,15):
    assert reply(i,43)==2
    painted()
    assert screen(i+1)==entry(i-1,False)
    assert screen(i+2)==entry(i,True)
for item,key in [(15,43),(14,45),(28,62),(14,60),(1,60),(64,45),(1,43),(1,155)]:
    assert reply(item,key)==2
    painted()
    if item==1 and key==60:
        assert screen(3)==entry(1,True)
        continue
    assert reply(item)==3+(item-1)%14
    painted()
    assert screen(3+(item-1)%14)==entry(item,True)
    for _ in range(24):reply(item)
    painted()
    assert sum(screen(i)[0]==158 for i in range(3,17))==1
assert reply(0,126)==2
painted()
assert not any(sum(screen(i)) for i in range(3,17))
assert reply(0,127,True)==0
for _ in range(23):reply(0,channels=True)
painted()
assert reply(0,43,True)==2
painted()
assert screen(3)==native(' CH  INSTRUMENT')
print('PASS: one-read movement, page focus, wrap, folder refresh and meter isolation')

# Simulate OS tick, keyboard and SIO entry points, not video hardware.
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
    def send(key,y,flags,keyboard=255):
        wait(0xe459)
        assert m[768:772]==[109,1,120,64]
        assert m[776:780]==[64,0,key,service]
        p=m[772]+256*m[773]
        m[p:p+64]=[80,68,1,service,y,flags,0,0]+[161]*40+[i%9 for i in range(16)]
        m[764]=keyboard
        cpu.p&=127
        if fail and key==86:
            if fail=='sio':cpu.p|=128
            if fail=='row':m[p+4]=24
            if fail=='service':m[p+3]=0
        cpu.step()
    send(63,4,int(service==225),118)
    wait(0xe459)
    assert m[0x230:0x232]==[192,99] and m[0x22f]==34
    assert m[0x63c0:0x63e0]==[112]*3+[66,0,96]+[2]*23+[65,192,99]
    assert m[0x60a0:0x60c0]==[161]*32
    for i in range(16):
        a=0x60c0+i*40
        n=i%9
        assert m[a:a+8]==([128]*n+[0]*(8-n) if service==225 else [161 if not i else 0]*8)
    send(86,20,0,27)
    if not fail:
        send(27,0,2)
        send(27,0,4)
    wait(0xc000)
    assert [m[r] for r in regs]==list(range(42,51))
    assert m[88:90]==[0,128] and m[0x8000:0x83c0]==[91]*960

for reason in (None,'sio','row','service'):
    panel_case('VGAGM',225,reason)
    panel_case('PICOMIDI',161,reason)
print('PASS: PD1 display list, bars, keys, stop, error exits and shadow restoration')
