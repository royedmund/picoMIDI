#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
typedef FILE *FIL;
typedef unsigned UINT;
typedef int FILINFO,FRESULT;
enum {FR_OK,FR_EXIST,FR_NO_FILE,FA_READ=4,FA_WRITE=8,FA_CREATE_NEW=16,FA_CREATE_ALWAYS=32,MP_LOADING,MP_ERROR};
static int f_open(FIL *f,const char *p,int mode){
    *f=fopen(p+3,mode==FA_READ?"rb":mode&FA_CREATE_NEW?"wbx":"wb");return !*f;
}
static int f_close(FIL *f){return fclose(*f);}
static int f_mkdir(const char *p){return !mkdir(p+3,0700)?0:errno==EEXIST?FR_EXIST:3;}
static int f_stat(const char *p,FILINFO *i){struct stat st;return stat(p+3,&st)?FR_NO_FILE:0;}
static unsigned f_size(FIL *f){fseek(*f,0,SEEK_END);unsigned n=ftell(*f);rewind(*f);return n;}
#define f_write(f,d,n,p) ((*(p)=fwrite(d,1,n,*(f))),0)
#define f_read(f,d,n,p) ((*(p)=fread(d,1,n,*(f))),0)
static int read_cfg(const char *p,char *s,unsigned n){
    FIL f;if(f_open(&f,p,FA_READ))return 0;
    unsigned k=fread(s,1,n,f);f_close(&f);return k>0&&k<n;
}
static uint8_t wire[256];static unsigned count,clock_ms;
static void din_byte(uint8_t b){assert(count<sizeof wire);wire[count++]=b;}
static uint32_t now_ms(void){return clock_ms;}
#include "../player/engine.c"
#define tx_count count
static unsigned q[10],pos,end;
#define uart_is_readable(x) (pos<end)
static unsigned din_read(void){return q[pos++];}
#define uart_getc(x) 0
static bool bypass;
static int mp_state(void){return 0;}
static void mp_directory_refresh(void){}
static void mp_directory_reply(unsigned n,U *r){memset(r,0,40);r[5]=1;strcpy((char*)r+8,"TEST.MID");}
static unsigned reads;
static int inside,largest=1;
static void mp_browser_reply(unsigned op,unsigned n,U *r){
    memset(r,0,40);
    reads++;
    if(op==1)inside=0;
    if(op==4)inside=1;
    r[5]=op==3?!inside:inside?largest:1;
    r[7]=inside?2:0;
    strcpy((char*)r+8,op==3?"BAND":op==2?inside?"CHILD.MID":"TEST.MID":inside?"BAND":"/MIDI");
}
static void mp_random_reply(unsigned op,U *r){
    memset(r,0,40);r[4]=op==3?6:0;r[5]=2;
}
static bool mp_browser_select(unsigned n){return n==1||n==2;}
static bool mp_start(void){return true;}
static void mp_load(void){}
static void mp_stop(void){}
static unsigned blocks;
static char files[30][81],main_text[30][81];
static bool shown;
bool gm_begin(void){return true;}
void gm_present(bool f){shown=f;}
void gm_file_line(unsigned r,unsigned c,const char *s){
    assert(r<30&&c<8&&strlen(s)<=80);
    strcpy(files[r],s);
}
void gm_line(unsigned r,unsigned c,const char *s){assert(r<30&&strlen(s)<=80);
    strcpy(main_text[r],s);
    if(r==9){
        blocks=0;
        for(;*s;s++) if((unsigned char)*s==0xa0) blocks++;
    }}
#include "../player/gm.inc"
int main(void){
    gm_control('?',0);gm_poll();
    assert(count==6&&!memcmp(wire,(U[]){240,126,127,6,1,247},6));
    U answer1[]={240,126,19,6,2,65,65,2,248,0,0,0,3,0,0,247};
    for(unsigned i=0;i<sizeof answer1;i++)gm_input(answer1[i]);
    gm_control(0,0);
    assert(gaia&&unit==19&&automatic&&device&&device->count==1&&last==0);
    assert(!strcmp(root,"0:/PROFILES/41/41020000")&&revision[1]==3);
    for(int i=0;i<16;i++)assert(dest[i]==i+1);
    gm_control('R',0);
    assert(count==23&&wire[8]==19&&wire[20]==110&&wire[21]==17);
    U system[123]={240,65,19,0,0,65,18,1};
    system[28]=15;system[122]=247;
    for(unsigned i=0;i<sizeof system;i++)gm_input(system[i]);
    assert(!received);
    system[121]=112;
    for(unsigned i=0;i<sizeof system;i++)gm_input(system[i]);
    gm_control(0,0);assert(synth==16&&!searching);
    gm_control('H',0);
    gm_control('O',0);gm_control('K',0);gm_control('M',0);gm_control('H',0);
    gm_control('W',0);assert(last==1);
    gm_control('D',0);assert(!gaia&&muted==0);
    gm_control('G',0);assert(gaia&&unit==19&&synth==2&&muted==2&&dest[0]==2);
    count=0;gm_note(144,50,90);gm_note(145,50,90);gm_note(153,36,70);gm_note(202,22,0);
    assert(count==8&&wire[0]==145&&wire[3]==153&&wire[6]==202);
    // Decode native cells the same way ANTIC mode 2 displays them.
    U pd[PD_SIZE];
    peak[15]=127;
    for(unsigned i=0;i<24;i++){
        gm_config(i?0:'?',pd);
        assert(!memcmp(pd,"PD",2)&&pd[2]==1&&pd[3]==PD_GM&&pd[4]==i);
        assert(pd[5]==1&&!pd[6]&&!pd[7]);
        if(!i)assert(pd[63]==8);
        char line[41]={0};
        for(unsigned x=0;x<40;x++){
            unsigned c=pd[8+x]&127;
            line[x]=c<64?c+32:c;
        }
        if(!i)assert(strstr(line,"GAIA"));
        if(i==1)assert(strstr(line,"ID $13"));
        if(i==4)assert(strstr(line,"01 02"));
        if(i==5)assert(strstr(line,"[MUTED]"));
    }
    peak[15]=0;
    puts("PASS: PD1 device, ID, destination, mute and activity");
    gm_control('Y',0);assert(count==14&&wire[12]==3);
    gm_control('S',0);clock_ms=1001;gm_control(0,0);
    assert(generic&&device&&strstr(message,"FALLBACK"));
    gm_control('B',0);gm_control('P',0);assert(gm_stream&&playing);
    U tmp[40];for(int i=0;i<24;i++)gm_row(i,tmp);
    unsigned before=reads;
    gm_control(127,1);assert(files_visible&&gm_stream);
    gm_note(145,60,127);gm_row(1,tmp);gm_row(4,tmp);
    assert(shown&&tmp[1]=='0'&&tmp[2]=='1');
    gm_vu(tmp);assert(tmp[0]=='V'&&tmp[1]=='U'&&tmp[3]==22);
    assert(strstr(files[7],"TEST.MID")&&reads==before);
    gm_control('V',1);assert(!files_visible&&gm_stream);
    for(unsigned v=0;v<=127;v++){
        peak[1]=v;
        gm_row(1,tmp);
        assert(blocks==(v+7)/8);
    }
    puts("PASS: VGA solid blocks for all velocities");
    puts("PASS: VGA selection and live Tab switch at peak velocity");
    gm_control('O',1);assert(dest[0]==1);
    gm_control('X',1);gm_control(0,0);assert(!gm_stream);
    assert(write_file("0:/PROFILES/41/41020000.A","bad",3,false));
    gm_control('G',0);assert(muted==2&&dest[0]==2);
    count=0;gm_control('T',0);
    for(int i=0;i<3;i++){clock_ms+=500;gm_poll();}
    assert(!test_step&&count==18&&!memcmp(wire,(U[]){144,60,72,128,60,0,145,60,72,129,60,0,153,36,72,137,36,0},18));
    gm_control('T',0);gm_control('X',0);assert(!test_step&&wire[21]==128);
    gm_control('S',0);
    for(int i=0;i<6;i++)q[end++]=inquiry[i];
    q[end++]=0x90;q[end++]=0x800;gm_poll();clock_ms+=1010;gm_control(0,0);
    assert(echo&&strstr(message,"ECHO")&&notes==1&&rx_count==8&&errors==1);
    gm_control('L',0);gm_row(3,tmp);
    assert(strstr(files[6],"[DIR]")&&strstr(files[6],"BAND"));
    largest=19;gm_control(155,0);gm_row(3,tmp);
    assert(child&&tracks==19&&strstr(files[6],"CHILD.MID"));
    gm_control('>',0);assert(track==15&&page_start==15);
    gm_control('-',0);assert(track==14&&page_start==1);
    gm_control('=',0);assert(track==15);
    gm_control('+',0);assert(track==1);
    gm_control('*',0);assert(track==15);
    gm_vu(tmp);assert(shown);
    before=reads;
    gm_control(' ',0);gm_vu(tmp);
    assert(!shown&&!playing&&track==15&&reads==before&&strstr(main_text[5],"CHILD.MID"));
    gm_control(126,0);assert(!child&&track==1);
    largest=0;gm_control(155,0);assert(!tracks&&child);
    gm_control(155,0);assert(!playing);
    gm_control('L',0);gm_control('=',0);gm_control(155,0);assert(playing);
    gm_control('X',1);gm_control(0,0);
    gm_control(27,0);assert(!session);
    gm_control(1,0);gm_control('G',0);assert(rack);
    for(int i=1;i<TARGETS;i++)assert(module[i]);
    gm_control('Z',0);assert(target[0]==EMT&&target[9]==RD&&target[2]==SC);
    for(unsigned n=0;n<=13;n++)gm_config(n?0:'?',pd);
    assert(pd[4]==13);
    const char *drum="RD-6    ---";
    for(unsigned n=0;drum[n];n++)assert((pd[PD_TEXT+8+n]&127)==drum[n]-32);
    muted=0;count=0;
    gm_note(192,4,0);gm_note(153,38,80);gm_note(137,38,0);gm_note(146,70,111);
    assert(count==11&&!memcmp(wire,(U[]){192,2,153,40,80,137,40,0,146,70,111},11));
    gm_control('W',0);gm_control('G',0);assert(target[9]==RD);
    gm_control('Q',0);assert(building);gm_control(0,0);assert(playlist&&track==1);
    gm_control(155,0);assert(playing);gm_control(0,0);assert(track==2&&playing);
    gm_control('X',1);gm_control(0,0);assert(!playing);
    gm_control('A',0);gm_control('G',0);assert(!rack&&muted==2&&dest[0]==2);
    count=0;gm_control('C',0);
    assert(sc55&&unit==16&&!muted&&device&&!strcmp(device->name,"ROLAND SC-55"));
    assert(!strcmp(root,"0:/PROFILES/SC55/SC55")&&!count);
    for(int i=0;i<16;i++)assert(dest[i]==i+1);
    gm_control('Y',0);
    assert(count==13&&!memcmp(wire,(U[]){240,65,16,66,17,64,0,4,0,0,1,59,247},13));
    gm_control('U',0);gm_control('M',0);gm_control('W',0);
    gm_control('G',0);assert(gaia&&!sc55&&muted==2);
    gm_control('C',0);assert(unit==17&&muted==1);
    gm_control('A',0);gm_control('C',0);assert(rack&&sc55&&muted==1&&unit==17);
    gm_control('U',0);gm_control('W',0);gm_control('A',0);gm_control('C',0);assert(!rack&&unit==17);
    gm_control('0',0);assert(rd_open&&rd.channel==10&&!rd.map);
    count=0;
    for(int i=0;i<8;i++){
        gm_control('1'+i,0);gm_control('T',0);
        assert(!memcmp(wire+6*i,(U[]){153,rd_note[i],100,137,rd_note[i],0},6));
    }
    gm_control('1',0);gm_control(' ',0);gm_control('J',0);
    gm_control('9',0);gm_control(' ',0);gm_control('J',0);gm_control('L',0);
    gm_control('C',0);gm_control('N',0);gm_control('U',0);
    gm_control('M',0);gm_control('E',0);
    assert(rd.first==0&&rd.last==1&&rd.pattern[1].length==1);
    count=0;gm_control('P',0);
    for(int i=0;i<125;i++)rd_ms();
    assert(rd_slot==1&&count==9&&!memcmp(wire,(U[]){153,36,127,137,36,0,153,36,127},9));
    for(int i=0;i<24;i++)gm_row(i,tmp);
    assert(!shown&&strstr(main_text[1],"RD-6"));
    gm_control('X',0);assert(!rd_run&&count==12);
    gm_control('D',0);gm_control('W',0);assert(rd_bank==0);
    gm_control('H',0);gm_control('W',0);assert(rd_bank==1);
    assert(write_file(rd_path[1],"bad",3,false));
    rd_loaded=false;rd_load();assert(rd_bank==0&&rd.channel==10&&rd.map);
    gm_control('G',0);count=0;gm_control('P',0);
    for(int i=0;i<499;i++)rd_ms();
    assert(count==25&&wire[0]==250);
    for(int i=1;i<25;i++)assert(wire[i]==248);
    gm_control('X',0);gm_control('R',0);assert(wire[25]==252&&wire[26]==251);
    for(int i=0;i<2500;i++)rd_ms();
    assert(!rd_run&&wire[count-1]==252);
    gm_control('0',0);assert(!rd_open);
    count=0;gm_note(153,38,90);gm_note(137,38,0);gm_note(201,1,0);gm_note(153,12,80);
    assert(count==6&&!memcmp(wire,(U[]){153,40,90,137,40,0},6));
    puts("PASS: RD-6 voices, accent, chain timing, SD recovery, DIN clock, watchdog and GM filtering");
    puts("PASS: SC-55 selection, routing, RQ1, recall and rack isolation");
    puts("PASS: VGAMULTI split, note off, shuffle, profile isolation and stop");
    puts("PASS: Atari folder entry, page boundary, parent, empty and Return playback");
    puts("PASS: direct DIN test, cancellation, echo, input and error counters");
    puts("PASS: GAIA ID, manual recall, GM timeout, routing, VGA and damaged record recovery");
}
