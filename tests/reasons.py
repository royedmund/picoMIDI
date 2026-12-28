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
