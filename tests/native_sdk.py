"""Exercise generator output as 6502 machine code in the pinned build tree."""
from pathlib import Path
import sys
from py65.devices.mpu6502 import MPU
sys.path.insert(0, str(Path.cwd()/'PICO/tools'))
from asm6502 import ASM
import pico_native as sdk

root = Path(__file__).resolve().parents[1]
assert Path(sdk.__file__).read_bytes() == (root/'sdk/pico_native.py').read_bytes()
for name in ('pico_bus', 'build_wifi', 'build_picoupd', 'pico_protocol'):
    src = Path('PICO/tools', name+'.py').read_text().lower()
    assert 'sdk.' in src and 'js(0xe459)' not in src and 'call(siov)' not in src
    assert '0x20,0xe459' not in src.replace(' ', '')

class Memory(list):
    def __setitem__(self, key, value):
        if isinstance(key, int) and 0x8000 <= key < 0x8400:
            self.stores += 1
        super().__setitem__(key, value)

def machine(a):
    mem = Memory([0]*65536)
    mem.stores = 0
    code = a.finish()
    mem[a.base:a.base+len(code)] = code
    return MPU(memory=mem, pc=a.base)

def run(cpu, end):
    for _ in range(1000):
        if cpu.pc == end:
            return
        cpu.step()
    raise AssertionError(hex(cpu.pc))

for unit in (0, 1, 2, 3):
    a = ASM(0x4000)
    if unit in (1, 2):
        sdk.disk_probe(a, unit, 0x6100)
        expected = [49,unit,82,64,0,97,unit+1,0,128 if unit==1 else 0,unit-1,1 if unit==1 else 4,0]
    else:
        direction = 128 if unit else 64
        sdk.transfer(a, 0x6161, 6, 0x71, 48, direction)
        expected = [109,1,113,direction,97,97,6,0,48,0,45,89]
    end = a.base + len(a.b)
    cpu = machine(a)
    cpu.memory[768:780] = [255]*10 + [45,89]
    run(cpu, 0xe459)
    assert cpu.memory[768:780] == expected
    cpu.memory[0xe459] = 0x60
    cpu.p |= 0x88
    run(cpu, end)
    assert cpu.p & 0x88 == 0x80 and cpu.sp == 255

for full in (False, True):
    a = ASM(0x4000)
    sdk.wifi_row(a, 0x6000, 0x8000, full)
    for table, shift in [('low',0), ('high',8)]:
        a.label(table)
        a.e(*[((0x8000+40*y+int(not full))>>shift)&255 for y in range(24)])
    a.label('loop')
    for row in (0, 6, 23, 24, 255):
        cpu = machine(a)
        mem = cpu.memory
        mem[0x6005] = row
        mem[0x6008:0x6030] = list(range(128,168))
        expected = [0]*1024
        width = 40 if full else 38
        if row < 24:
            start = row * 40 + int(not full)
            expected[start:start+width] = list(range(128,128+width))
        run(cpu, a.labels['loop'])
        assert mem[0x8000:0x8400] == expected
        assert mem.stores == (width if row < 24 else 0)
        cpu.pc, mem.stores = a.base, 0
        run(cpu, a.labels['loop'])
        assert mem.stores == 0
print('PASS SDK DCB, disk geometry, flags, WF1 row bounds, inverse, borders and unchanged cells')

a=ASM(0x4000)
sdk.transfer(a,0x6000,5,120,64)
sdk.verify_transport(a)
a.a(0x20,0xe459)
a.e(0xd8)
try:
    sdk.verify_transport(a)
except ValueError:
    pass
else:
    raise AssertionError("SDK bypass accepted")
