"""Extend the patched VGA8 stage. Only unique upstream anchors are accepted."""
from pathlib import Path

def extend(fw,edit):
    term=fw/'wifi/console.c'
    edit(term,'void console_raw(uint8_t c){',r'''// Command 23 is the full-height DEC session. Keep ANSI high bytes as glyphs.
static bool vt200(void){return vga_console && rows==30 && !ansi;}
void console_raw(uint8_t c){
    if(vt200() && c>=0x80 && c<=0x9f){
        if(c==0x9c){esc=TEXT;return;}
        if(esc==STRING || esc==STRING_ESC)return;
        mark();
        switch(c){
        case 0x84: case 0x85: case 0x88: case 0x8d: case 0x90:
        case 0x9b: case 0x9d: case 0x9e: case 0x9f: escape_byte(c-64);break;
        default:break;
        }
        mark();return;
    }''')
    edit(term,'static void csi(uint8_t c){','static bool vt200(void);\nstatic void csi(uint8_t c){')
    edit(term,'    if(private_csi){',r'''    if(private_csi){
        if(vt200() && c=='n'){
            if(param[0]==6){
                char s[32];
                snprintf(s,sizeof s,"\033[?%u;%uR",(unsigned)(y-(origin?top:0)+1),(unsigned)x+1);
                reply(s);
            }else if(param[0]==15)reply("\033[?13n");
            return;
        }''')
    edit(term,'            if(ansi)telnet_out',"""            if(vt200()){name[6]='2';name[7]='2';name[8]='0';}
            if(ansi)telnet_out""")
    src=term.read_text()
    da=r'vga_console?"\033[?6c"'
    assert src.count(da)==2
    term.write_text(src.replace(da,r'vt200()?"\033[?62;6c":'+da))
    edit(fw/'wifi/gfx_service.h','if(op>8||','if(op>9||')
    edit(fw/'wifi/gfx.inc','    if(op==8){', '''    if(op==9){
        // A bounded, retry-safe 640 x 8 Mandelbrot strip. Q12, no float or heap.
        if(p[0]>=60)return false;
        for(unsigned i=1;i<84;i++)if(p[i])return false;
        for(int y=p[0]*8;y<p[0]*8+8;y++){
            for(int col=0;col<80;col++){
                uint32_t word=0;
                for(int bit=0;bit<8;bit++){
                    int a=(col*8+bit-432)*20,b=(y-240)*20;
                    int u=0,v=0,k=0;
                    // Previous magnitude <= 2 bounds the next below 7 in Q12.
                    while(k<32 && u*u+v*v<=4*4096*4096){
                        int t=(u*u-v*v)/4096+a;
                        v=2*u*v/4096+b;u=t;k++;
                    }
                    word|=(uint32_t)(k==32?0:1+k%7)<<(3*bit);
                }
                pixels[y][col]=word;
            }
        }
        return true;
    }
    if(op==8){''')
    # Reuse a packed word on uniform clears instead of masking 38,400 words.
    edit(fw/'wifi/gfx.inc','for(int r=0;r<480;r++)gfx_span(0,639,r,c);',
         'uint32_t solid=rgb111(c)*0x249249u;\n        for(int r=0;r<480;r++)for(int i=0;i<80;i++)pixels[r][i]=solid;')
