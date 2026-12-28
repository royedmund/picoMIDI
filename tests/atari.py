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
cpu,m=load('VGAGM')
m[764]=255
assert run(cpu,0xffff)==list(range(192,216))
assert m[0x8000:0x8000+920]==[33]*920
cpu,m=load('DINLINK')
cpu.stPushWord(0xbfff)
assert run(cpu,0xc000)==[128] and m[778]==84
print('PASS: BW-DOS COM entry points, player and THRU')
# Pin the original tree-random multi client rather than the GM row protocol.
import hashlib, json
classic=(release/'VGAMULTI.COM').read_bytes()
digest=hashlib.sha256(classic).hexdigest()
assert digest=='5236792235b275b813d274f70727599865c63fc503e6d2b2e0453908df564c04'
assert json.loads((release/'MANIFEST.json').read_text())['D2']['MUSIC>VGAMULTI.COM']==digest
print('PASS: original VGAMULTI client and D2 manifest')
# Inspect both ATASCII and ANTIC screen strings, including D2-only clients.
for text in (b'USB READY',b'USB HOST',b'CHECK USB',b'USB MIDI',b'FOR USB',b'USB /',b'USB ERROR',b'USB  00'):
    assert text not in image and bytes(x-32 for x in text) not in image, text
assert bytes.fromhex('c944d01fad0160c949d018ad0260c94ed011ad0360c921') in image
print('PASS: DIN client status checks and display labels')
