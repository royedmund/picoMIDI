#define STUDIO_HOST
#include "../studio/studio.c"
static uint8_t packet[64];
static void key(int k){
    static int phase;
    phase^=8;
    assert(studio_request(PD_LIVE|phase,k,packet));
    assert(packet[3]==PD_LIVE&&packet[4]<24);
}
static void din(int st,int a,int b){
    memcpy(input,(uint8_t[]){st>>4,st,a,b},4);
    studio_tick();studio_tick();
}
static void expect(int st,int a,int b){
    assert(sent==3&&output[0]==st&&output[1]==a&&output[2]==b);sent=0;
}
int main(void){
    key('?');key('Z');
    assert(s->sc&&!s->fb.loaded&&s->g.count==20);
    for(int i=0;i<sent;i++)assert(output[i]!=240);
    sent=0;
    din(0x92,36,89);expect(0x90,36,89);
    din(0x82,36,24);expect(0x80,36,24);
    din(0xb2,64,127);expect(0xb0,64,127);
    din(0xe2,0,64);expect(0xe0,0,64);
    int notes[]={36,38,39,42,45,48,46,49},cc[]={7,10,1,11,91,93,7,91};
    for(int i=0;i<8;i++){
        din(0x99,36+i,100+i);expect(0x99,notes[i],100+i);
        din(0x99,36+i,0);expect(0x99,notes[i],0);
        din(0x89,36+i,1);expect(0x89,notes[i],1);
        din(0xb2,16+i,42+i);expect(i<6?0xb0:0xb9,cc[i],42+i);
    }
    din(0x99,80,117);din(0xb0,85,127);din(0x92,128,1);
    key('R');key(' ');assert(!s->record&&!s->playing&&!sent);
    key('H');assert(!s->g.wide&&sent==6&&output[1]==48);sent=0;
    control((uiAction){.key=SLIDER+6,.value=3});studio_tick();expect(185,7,51);
    key('1');key('>');expect(176,7,43);
    key('P');assert(sent==2&&output[0]==192&&output[1]==1);
    key('T');din(178,30,111);key('T');assert(!s->fb.learn&&s->fb.map[0]==16);
    key('T');sent=0;
    for(int i=0;i<8;i++){din(178,30+i,64);din(178,30+i,65);}
    assert(s->fb.learn==15);
    for(int i=0;i<8;i++){din(153,42+i,83);din(137,42+i,0);}
    key(0);assert(s->fb.loaded&&sizes[3]==56&&!sizes[1]);
    key(27);assert(!s&&(packet[5]&PD_EXIT));
    key('?');key('Z');assert(s->fb.loaded);sent=0;
    din(178,37,99);expect(185,91,99);
    din(153,49,90);expect(153,49,90);
    din(137,49,0);expect(137,49,0);
    key('X');assert(sent>=6);key(27);
    puts("PASS SC-55 routing, eight pads, eight knobs, SD persistence, mouse, panic and exit");
}
