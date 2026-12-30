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
    key('?');assert(sent==480&&!s->unit&&s->fb.kit&&!s->fb.loaded);
    key('?');assert(sent==480);sent=0;
    din(176,16,127);assert(s->fb.part==4);
    din(176,18,127);
    assert(sent==8&&!memcmp(output,(uint8_t[]){240,67,117,0,28,5,47,247},8));
    din(176,80,127);din(176,80,0);
    assert(s->fb.page==1);
    din(176,16,99);
    assert(sent==16&&!memcmp(output+8,(uint8_t[]){240,67,117,0,25,8,99,247},8));
    // A fast pair of changes yields one volatile label for the last one.
    for(int i=0;i<7;i++){
        clock_us+=i?6000:90000;studio_tick();studio_tick();
        int ch="2VOL 99"[i];
        assert(!memcmp(output+16+9*i,(uint8_t[]){240,67,117,0,24,64+i,ch&15,ch>>4,247},9));
    }
    assert(sent==79);
    key('Y');din(176,17,50);clock_us+=200000;studio_tick();studio_tick();
    assert(sent==87);key('Y');
    s->tail=0;s->head=504;
    assert(!fb_send(0,5,4)&&s->head==504);
    s->tail=s->head=0;sent=0;
    key('G');assert(!sent);key('G');assert(sent==480&&s->fb.kit);
    for(int i=96;i<480;i+=8){
        assert(output[i]==240&&output[i+7]==247&&output[i+4]>=24&&output[i+4]<=31);
        for(int j=1;j<7;j++)assert(output[i+j]<128);
    }
    sent=0;
    for(int i=0;i<8;i++){
        din(153,36+i,80+i);key(0);
        assert(packet[PD_BARS+1+i%4]==(80+i+15)/16);
        din(137,36+i,0);
        assert(!memcmp(output+6*i,(uint8_t[]){145+i%4,i<4?48:60,80+i,129+i%4,i<4?48:60,0},6));
    }
    din(144,60,95);din(176,16,127);din(144,60,0);
    assert(output[48]==144&&output[51]==144);
    din(176,85,127);din(176,85,0);assert(s->fb.part==0);
    for(const char *k="RNWUL ";*k;k++)key(*k);
    key(9);assert(!s->browser&&!s->record&&!s->playing&&!s->changed&&!used);
    din(176,83,127);key(0);
    for(int i=0;i<16;i++)assert(!packet[PD_BARS+i]);
    key('T');din(176,25,100);din(176,25,99);assert(s->fb.learn==2);
    key('T');assert(!s->fb.learn&&s->fb.map[0]==16);
    key('T');
    for(int i=0;i<14;i++)din(176,30+i,127);
    for(int i=0;i<8;i++)din(153,48+i,80);
    assert(!s->fb.learn&&s->fb.map[0]==30);
    din(176,30,0);assert(s->fb.part==0);
    fb_mmc((uint8_t[]){4,240,127,127});
    fb_mmc((uint8_t[]){7,6,6,247});assert(!s->record&&s->fb.part==1);
    fb_mmc((uint8_t[]){4,240,127,127});
    fb_mmc((uint8_t[]){7,6,1,247});assert(!s->record);
    key('B');din(176,64,127);key('C');assert(s->fb.part==0);
    din(176,64,0);key('C');assert(s->fb.part==1);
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
    puts("PASS AXFB01 desktop, SysEx, kit, pads, live-only buttons, LCD labels, meters, learn, SD and exit");
}
