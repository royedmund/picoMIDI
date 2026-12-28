from py65.devices.mpu6502 import MPU
from pathlib import Path
import sys
sdk=Path(__file__).resolve().parents[1]/'sdk'
cpu=MPU()
m=cpu.memory
ml=[int(v) for line in (sdk/'basic.txt').read_text().splitlines() if ' DATA ' in line for v in line.split(' DATA ')[1].split(',')]
assert len(ml)==88
m[0x4000:0x4058]=ml
m[0xe459]=0x60
cpu.pc=0x4000
cpu.stPushWord(0xbfff)
for n in (9,6,84,128,117,0x5000):cpu.stPush(n&255);cpu.stPush(n>>8)
cpu.stPush(6)
for i in range(150):
    if cpu.pc==0xe459:
        assert m[768:780]==[109,1,117,128,0,80,6,0,84,0,9,0]
        m[771]=1
    if cpu.pc==0xc000:break
    cpu.step()
assert cpu.pc==0xc000 and m[212:214]==[1,0]
exe=Path(sys.argv[1]).read_bytes()
assert exe[:4]==bytes.fromhex('ffff0048')
m[0x4800:0x4800+len(exe)-12]=exe[6:-6]
cpu.pc=0x4800
cpu.stPushWord(0xbfff)
calls=[]
for i in range(2000):
    if cpu.pc==0xe459:
        calls.append((m[770],m[771],m[776],m[778]))
        m[771]=1
    if i>900:m[764]=0
    if cpu.pc==0xc000:break
    cpu.step()
assert cpu.pc==0xc000 and calls==[(73,64,8,0),(116,64,12,1),(117,128,84,3),(116,64,12,2)],calls
print('PASS BASIC USR stack, SIO DCB and ca65 graphics lifecycle')
