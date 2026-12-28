import sys
sys.path.insert(0,'PICO/tests')
from test_picoupd import Machine
for code,label in enumerate(('FILE','PACKAGE','SAME OR OLDER','CHECKSUM','NO SAFE A/B',
                             'SECOND CORE','WRITE','VERIFY','DISABLED','BOOT'),1):
    m=Machine()
    m.pre=(3,code)
    m.run('wait_esc')
    assert label in m.row(15) and m.ops==['F','H'], (code,m.row(15),m.ops)
print('PASS: ten updater explanations, no flash requests')
for value,video,flash in [(0x12,'STARTED','OUTSIDE A/B'),(0x24,'RETRIED OK','PAIR MISSING'),
                          (0x75,'SCAN STALLED','BOOT FAILED'),(0x36,'GPIO BUSY','TARGET FAILED')]:
    m=Machine()
    m.pre=(3,5)
    sio=m.sio
    def status():
        sio()
        m.m[0x600f]=value
    m.sio=status
    m.run('wait_esc')
    assert video in m.row(3) and flash in m.row(6) and m.ops==['F','H']
print('PASS: boot diagnostics on Atari without any write requests')
