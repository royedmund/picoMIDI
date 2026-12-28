import sys,os,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'recovery'))
import Provision as p
uf=(p.ROOT.parent/'firmware/0.9.6/atari_sio_updater.uf2').read_bytes()
app=b''.join(uf[i+32:i+288] for i in range(512,len(uf),512))
before=app.ljust(p.SIZE,b'\xff')
table=(p.ROOT/'table.bin').read_bytes()
update=(p.ROOT/'UPDATE/ATARISIO.UPD').read_bytes()
class Test(unittest.TestCase):
 def test_layout(self):
    image=p.prepare(before,table,update)
    self.assertEqual(image[:len(table)],table)
    self.assertEqual(image[p.A:p.A+p.LEN],app)
    self.assertEqual(len(image)%4096,0)
    self.assertLess(len(image),p.B)
    self.assertEqual(app[316:320],bytes.fromhex('42012110'))
    self.assertEqual(update[48+316:48+320],bytes.fromhex('42012190'))
    for b,n in [(app,6),(update[48:],7)]:
        self.assertEqual(b.count(b'ATARISIO-W235'),1)
        self.assertIn(b'ATARISIO-W235'+bytes([0,9,n]),b)
 def test_bad_inputs(self):
    for d in (before[:-1],b'x'+before[1:],before[:p.B]+b'x'+before[p.B+1:],table+before[len(table):],app+b'x'+before[len(app)+1:]):
        self.assertRaises(ValueError,p.prepare,d,table,update)
    self.assertRaises(ValueError,p.prepare,before,table[:-1],update)
    self.assertRaises(ValueError,p.prepare,before,table,update[:-1])
 def test_flow(self):
    for scenario in ['normal','cancel','changed','corrupt']:
        writes=[]
        def run(args,cwd,check):
            if args[1]=='save':
                data=before
                if writes: data=writes[0]+before[len(writes[0]):]
                if (scenario=='changed' and args[-1]=='recheck.bin') or (scenario=='corrupt' and writes):data=data[:-1]+b'x'
                (cwd/args[-1]).write_bytes(data)
            elif args[1]=='load':
                self.assertEqual((cwd/'before.bin').read_bytes(),before)
                writes.append((cwd/'migration.bin').read_bytes())
            else:self.assertEqual(args[1],'info')
        with tempfile.TemporaryDirectory() as folder:
            q=Path(folder)
            (q/'UPDATE').mkdir()
            (q/'UPDATE/ATARISIO.UPD').write_bytes(update)
            (q/'table.bin').write_bytes(table)
            with patch.object(p,'ROOT',q),patch.object(p,'tool',return_value='picotool'),patch.object(p.subprocess,'run',run),patch('builtins.input',return_value='' if scenario=='cancel' else 'YES'):
                if scenario in ['changed','corrupt']: self.assertRaises(ValueError,p.main)
                else:p.main()
            self.assertEqual(len(writes),int(scenario in ['normal','corrupt']))
if __name__=='__main__': unittest.main()
