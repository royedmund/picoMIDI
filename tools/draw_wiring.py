from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics as fm
from reportlab.pdfbase.ttfonts import TTFont
for key,suf in [('R',''),('B','-Bold')]:fm.registerFont(TTFont(key,'/usr/share/fonts/truetype/dejavu/DejaVuSans'+suf+'.ttf'))
w,h=842,595
c=Canvas('docs/Bench-wiring.pdf',pagesize=(w,h),invariant=1)
c.setTitle('picoMIDI 0.9.4 | Pico 2 W wiring and jumper reference')
ink='#122E48';sub='#425F71';teal='#006B62';red='#AC321B';blue='#1656A4';gold='#935004';light='#EDF4F8';grey='#536674'
def txt(x,y,s,n=12,col=ink,b=True,limit=800):
 font='B' if b else 'R';sz=min(n,n*limit/fm.stringWidth(s,font,n));assert sz>=9,(sz,s)
 c.setFont(font,sz);c.setFillColor(HexColor(col));c.drawString(x,h-y,s)
def box(x,y,W,H,col=light):
 c.setFillColor(HexColor(col));c.roundRect(x,h-y-H,W,H,5,fill=1,stroke=0)
def wire(x,y,X,Y,col=ink,a=0,lw=2):
 c.setStrokeColor(HexColor(col));c.setLineWidth(lw);c.line(x,h-y,X,h-Y)
 if a:
  z=X if a==1 else x
  for d in (-4,4):c.line(z,h-y,z-8*a,h-y+d)
def dot(x,y,col):
 c.setFillColor(HexColor(col));c.circle(x,h-y,3,stroke=0,fill=1)
def start(i,title,desc):
 box(28,24,786,28,ink);txt(42,43,'picoMIDI     /     HARDWARE     •     0.9.4',11,'#FFFFFF');txt(727,43,'0%d   /   04'%i,11,'#FFFFFF')
 txt(32,84,title,23);txt(32,108,desc,12,sub,False,776)
 wire(30,549,812,549,teal,0,1);txt(32,571,'PICO 2 W     /     GP = GPIO NUMBER     •     ( ) = PHYSICAL PICO PIN',10,sub);txt(634,571,'28 DEC 2026    /    REV 1',10,teal)
def note(y,label,msg,col=teal):
 txt(33,y,label,11,col,True,134);txt(180,y,msg,11,ink,False,626)
def rows(headers,items):
 for x,W,s in zip([30,301,572],[241,240,240],headers):
  box(x,130,W,30,ink);txt(x+12,150,s,11,'#FFFFFF')
 for i,(left,mid,right,col,a) in enumerate(items):
  y=184+i*43
  for x,W,s in [(30,241,left),(572,240,right)]:
   box(x,y-16,W,32);txt(x+12,y+5,s,13,ink,True,W-23)
  wire(271,y,572,y,col,a);box(329,y-13,184,26,'#FFFFFF');txt(342,y+4,mid,11,col,True,160)
start(1,'Midimuso picoMIDI   /   DIN selectors','Set one shunt per selector bank with power off. Match the printed GPIO numbers. The diagram shows functions, not board orientation.')
rows(['PICO 2 W','CARRIER  /  JUMPER','5-PIN DIN CONNECTION'],[
('GP5   (7)     UART1 RX','IN     •     RX 05','IN   ←   synth OUT',teal,-1),
('GP4   (6)     UART1 TX','OUT 1     •     TX 04','OUT 1   →   synth IN',blue,1),
('GP8   (11)   PIO output','OUT 2     •     TX 08','OUT 2   →   optional THRU',gold,1)])
txt(32,320,'POWER   /   USB-ONLY BENCH CONFIGURATION',12,teal)
note(349,'Pico USB','Use one adequate 5 V USB source. Leave J16, the two-pin power override, OPEN.',red)
note(374,'External inputs','Leave the 12 V barrel and Eurorack inputs disconnected. The 12 V selector is unused.')
note(399,'Local +5 V','Use VBUS (40) for the HCT buffer and verified 5 V SD module only. Share GND.')
note(424,'Local +3.3 V','3V3 OUT (36) feeds the GPIO pull-up. Never connect VBUS to 3V3 OUT.')
note(449,'Signal path','The carrier provides the DIN drivers and input optocoupler. Do not wire DIN pins directly to GPIO.')
note(474,'Conflicts','Clear RX 01, TX 00 and OUT 2 TX 04. GP0/1 serve SIO. GP12 serves blue video.')
note(499,'First sound','THRU starts off. Use VGAGM → C → T with the SC-55 and low audio volume. Avoid feedback loops.')
note(524,'Reference','See the bundled Midimuso manual for component-level circuits and assembly diagrams.')
c.showPage()
start(2,'Waveshare VGA PS2 Board   /   RGB111','640 × 480, eight colours. The right column gives the 20-pin board header and the 15-pin monitor connector separately.')
rows(['PICO 2 W','SIGNAL','HEADER    /    VGA SOCKET'],[
('GP10   (14)','Red   •   VGA_R2','15    /    pin 1',red,1),('GP11   (15)','Green   •   VGA_G2','11    /    pin 2',teal,1),('GP12   (16)','Blue   •   VGA_B2','16    /    pin 3',blue,1),('GP14   (19)','Vertical   •   VGAVS','8      /    pin 14',gold,1),('GP15   (20)','Horizontal   •   VGAHS','7      /    pin 13',gold,1),('GND   (18)','Signal ground','3 or 4    /    board ground',grey,0)])
note(452,'Colour network','Use the onboard weighted resistors. Connect only the numbered R2, G2 and B2 inputs.')
note(478,'Leave open','Plain R/G/B, other colour bits, VCC and PS/2. Leave GP13 free.',red)
note(504,'Monitor','Use a VGA cable from the board to the display. Select its VGA input before starting the Pico.')
note(530,'Expected','Look for the 0.9.4 banner and colour strip. The VGA screen stays independent of Atari video.')
c.showPage()
start(3,'Catalex microSD adapter   /   SPI0','V1.0 board marked 11/01/2013. Rows follow the printed connector labels from CS to GND. Confirm module type before applying power.')
rows(['PICO 2 W','SPI0  /  POWER','CATALEX HEADER'],[
('GP17   (22)','Select   •   active low','CS',gold,1),('GP18   (24)','Clock','SCK',blue,1),('GP19   (25)','Pico to card','MOSI',blue,1),('GP16   (21)','Card to Pico','MISO',teal,-1),('VBUS   (40)','+5 V   •   regulated board','VCC',red,1),('GND   (23)','Common ground','GND',grey,0)])
note(452,'Check VCC','Use 5 V only on a verified 5 V-input adapter with onboard 3.3 V regulator and level conversion.',red)
note(478,'Other boards','A bare socket or 3.3 V-only breakout requires 3.3 V. Never apply 5 V to a card or SPI signal.',red)
note(504,'Card layout','FAT32. Put extracted PICOHD.IMG at the root. Use /MIDI for songs and /PROFILES for settings.')
note(530,'Expected','Keep SPI wires short. Check for SD mounted, then confirm the image by booting BW-DOS.')
c.showPage()
start(4,'Atari SIO   /   74HCT244N and two 1 kΩ inputs','Pico 2 W only. Use the numbered contacts on the Atari 13-pin connector. Check continuity before wiring a mirrored solder-side view.')
def tag(x,y,w,s):
 box(x,y-16,w,32);txt(x+9,y+4,s,12,ink,True,w-17)
def res(x,y,w,s,col):
 c.setStrokeColor(HexColor(col));c.setFillColor(HexColor('#FFFFFF'));c.rect(x,h-y-11,w,22,fill=1,stroke=1);txt(x+8,y+4,s,11,col,True,w-16)
tag(30,208,146,'GP0 TX  (1)');wire(176,208,328,208,blue,1);dot(208,208,blue)
wire(208,208,208,135,blue);res(166,164,84,'R1   4.7 kΩ',blue);txt(167,129,'3V3  (36)',11,blue)
box(328,143,219,135,light);txt(341,166,'U1   /   74HCT244N',14);txt(341,187,'20   +5 V       10   GND',11,sub)
txt(341,212,'1   /1OE',12,blue);txt(464,212,'1Y1   18',12,blue)
txt(341,239,'2   1A1    →    GND',12);txt(341,261,'19   /2OE    →    +5 V',12)
wire(547,208,664,208,blue,1);txt(563,196,'LOW / Hi-Z',10,blue);tag(664,208,148,'3   DATA IN')
wire(590,138,590,159,red);wire(571,159,609,159);wire(571,166,609,166);wire(590,166,590,182);txt(604,145,'+5 V  (40)',10,red);txt(615,163,'C1   100 nF at U1',10);txt(604,182,'GND',10)
for j,(s,r,t,col) in enumerate([('GP1 RX  (2)','R2    1 kΩ','5   DATA OUT',teal),('GP2  (4)','R3    1 kΩ','7   /COMMAND',gold),('GND  (3)','','6   GROUND',grey)]):
 y=314+j*43;tag(30,y,146,s);tag(664,y,148,t);wire(176,y,664,y,col,-1 if r else 0)
 if r:res(371,y,95,r,col)
note(440,'Unused U1 pins','Ground 4, 6, 8, 11, 13, 15 and 17. Leave outputs 3, 5, 7, 9, 12, 14 and 16 open.')
note(463,'Atari supply','Only SIO 3, 5, 6 and 7 are used. Leave 10, 12 and every other unused contact open.',red)
note(486,'Receive limits','R2 and R3 limit current only. GP1 and GP2 must be inputs with 3.3 V I/O power present.',red)
note(509,'Power sequence','Pico and U1 on first, Atari on last. Switch the Atari off first. Never hot-plug the SIO lead.',red)
note(532,'Bench links','Remove temporary pull-ups from SIO 3 and 5 before connecting. R1 stays at U1 pin 1.')
c.showPage();c.save()
