"""Run FBTEST in py65. Mock OS CIO/SIO, use the real C scheduler and serializer."""
import ctypes as c
import sys
from pathlib import Path
from py65.devices.mpu6502 import MPU
lib=c.CDLL(sys.argv[2])
data=Path(sys.argv[1]).read_bytes()
def wire():
    return bytes((c.c_ubyte*256).in_dll(lib,'wire'))[:c.c_int.in_dll(lib,'count').value]
def word(m,p):return m[p]+256*m[p+1]
def test(mode):
    cpu=MPU();m=cpu.memory
    pos=2
    while pos<len(data):
        lo=word(data,pos);n=word(data,pos+2)-lo+1;pos+=4
        assert n>0 and len(data)>=pos+n
        m[lo:lo+n]=data[pos:pos+n];pos+=n
    cpu.pc=word(m,736);cpu.stPushWord(0xbfff)
    m[0xe459]=m[0xe456]=96
    lib.reset();log=[];screen=[];gen=0;closed=False;polls=0
    for _ in range(4000000):
        if cpu.pc==0xc000:break
        if cpu.pc==0xe456:
            p=word(m,836);n=word(m,840)
            line=bytes(m[p:p+n]).split(b'\x9b')[0]
            assert len(line)<=38,line
            screen.append(line)
        if cpu.pc==0xe459:
            cmd=m[770];op=m[778];ptr=word(m,772)
            assert m[768:770]==[109,1]
            m[771]=1
            if cmd==119:
                assert lib.load(bytes(m[ptr:ptr+128]))
                gen=1
            elif cmd==118:
                if op==2:assert lib.play(m[779])
                if op==0:lib.tick(120)
                if op==4:closed=True;lib.stop()
                m[ptr:ptr+16]=list(b'MUS1')+[1,int(op!=4),lib.state(),1,4,1,lib.position(),gen,0,0,0,0]
                if mode==5 and op==2:m[ptr]=0
            else:
                assert cmd==82 and op in (1,2)
                buf=(c.c_ubyte*64)()
                lib.pollrx(buf,mode)
                m[ptr:ptr+64]=list(buf)
                if mode==4:m[ptr+6]=7
                if mode==6:m[771]=138
                if screen[-1].startswith(b'LISTENING'):m[764]=28
            cpu.p&=127
        cpu.step()
    else:raise AssertionError(mode)
    expected=[b'PASS',b'NO RETURN',b'PARTIAL',b'PARTIAL',b'PICO RX',b'PICO PLAYBACK',b'PICO RX'][mode]
    assert any(line.startswith(expected) for line in screen), screen
    if mode<4:assert closed
    if mode==0:
        assert screen[2:6]==[b'RX 90 3C 58',b'RX 80 3C 00',b'RX 90 43 60',b'RX 80 43 00'],screen
    print('PASS',mode,expected)
for i in range(7):test(i)
