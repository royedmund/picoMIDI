#define STUDIO_HOST
#include "../studio/studio.c"
static uint8_t packet[64];
static void key(int k){
    static int phase;
    phase^=8;
    assert(studio_request(PD_FB|phase,k,packet));
    assert(packet[3]==PD_FB&&packet[4]<24);
}
static void din(int st,int a,int b){
    memcpy(input,(uint8_t[]){st>>4,st,a,b},4);
    studio_tick();studio_tick();
}
int main(void){
    uiDesktop d={0};deskKey(&d,'3');
    for(int i=0;i<6;i++)deskKey(&d,'=');
    assert(apps[d.index].id==46);
    deskKey(&d,'-');assert(apps[d.index].id==26);
    key('?');assert(sent==480&&s->unit==120&&s->fb.kit&&!s->fb.loaded);
    key('?');assert(sent==480);sent=0;
    din(176,16,127);assert(s->fb.part==7);
    din(176,18,127);
    assert(sent==8&&!memcmp(output,(uint8_t[]){240,67,117,0,31,5,47,247},8));
    din(176,81,127);din(176,81,0);
    assert(s->fb.page==3);
    din(176,16,99);
    assert(sent==17&&!memcmp(output+8,(uint8_t[]){240,67,117,0,31,80,3,6,247},9));
    s->tail=0;s->head=504;
    assert(!fb_send(0,5,4)&&s->head==504);
    s->tail=s->head=0;sent=0;
    key('G');assert(!sent);key('G');assert(sent==480&&s->fb.kit);
    for(int i=96;i<480;i+=8){
        assert(output[i]==240&&output[i+7]==247&&output[i+4]>=24&&output[i+4]<=31);
        for(int j=1;j<7;j++)assert(output[i+j]<128);
    }
    din(176,85,127);din(176,85,0);assert(s->record);
    for(int i=0;i<8;i++){
        din(153,36+i,80+i);clock_us+=125000;din(137,36+i,0);
        Event e=song()->e[2*i];
        assert(e.st==145+i%4&&e.a==(i<4?48:60)&&e.b==80+i&&partner(song(),2*i)==2*i+1);
    }
    din(144,60,95);din(176,16,127);din(144,60,0);
    assert(partner(song(),16)==17);
    din(176,83,127);assert(!s->record&&song()->n==18);
    key('W');assert(!s->changed);key('N');key(9);key(155);assert(song()->n==18);
    din(176,80,127);din(176,84,127);assert(s->playing&&s->loop);
    clock_us+=1100000;studio_tick();assert(s->playing);
    din(176,83,127);assert(!s->playing);
    key('T');din(176,25,100);din(176,25,99);assert(s->fb.learn==2);
    key('T');assert(!s->fb.learn&&s->fb.map[0]==16);
    key('T');
    for(int i=0;i<14;i++)din(176,30+i,127);
    for(int i=0;i<8;i++)din(153,48+i,80);
    assert(!s->fb.learn&&s->fb.map[0]==30);
    din(176,30,0);assert(s->fb.part==0);
    fb_mmc((uint8_t[]){4,240,127,127});
    fb_mmc((uint8_t[]){7,6,6,247});assert(s->record);
    fb_mmc((uint8_t[]){4,240,127,127});
    fb_mmc((uint8_t[]){7,6,1,247});assert(!s->record);
    din(176,64,127);key('C');assert(s->fb.part==0);
    din(176,64,0);key('C');assert(s->fb.part==1);
    key(27);assert(s&&s->confirm==27);
    key(27);assert(!studio_active()&&packet[5]==4);
    sent=0;key('?');assert(s->fb.loaded&&s->fb.map[0]==30&&sent==480);
    s->fb.map[0]=77;assert(fb_profile(true));assert(sizes[1]==56&&sizes[2]==56);
    key(27);cfg[2][19]^=1;key('?');assert(s->fb.loaded&&s->fb.map[0]==30);
    key(27);sizes[1]=5;key('?');assert(!s->fb.loaded&&s->fb.map[0]==16);key(27);
    sent=0;key('?');key('T');
    for(int i=0;i<8;i++)din(176,16+i,63);
    for(int i=0;i<6;i++){
        fb_mmc((uint8_t[]){4,240,127,127});
        fb_mmc((uint8_t[]){7,6,10+i,247});
    }
    for(int i=0;i<8;i++)din(185,35+i,127);
    key(0);assert(s->fb.loaded);key(27);key('?');
    assert(s->fb.loaded&&s->fb.map[8]==2058);
    din(185,35,100);assert(s->fb.pad==14&&s->lastnote==48);
    din(185,35,0);key(27);
    puts("PASS AXFB01 desktop, SysEx, kit, pads, transport, learn, SD and exit");
}
