#define STUDIO_HOST
#include "../studio/studio.c"
static uint8_t p[64];
static void call(int id,int key){
    assert(studio_request(id,key,p));
    assert(p[0]=='P'&&p[1]=='D'&&p[2]==1&&p[3]==(id&247)&&p[4]<24);
}
static void capture(void){
#ifdef CAPTURE
    FILE *f=fopen(s->g.wide?"MIDIBEAT-H":title(),"wb");assert(f);
    fwrite(video,sizeof video,1,f);fclose(f);
#endif
}
int main(void){
    call(234,'?');call(226,155);call(226,155);
    assert(song()->n==2&&partner(song(),0)==1);capture();
    call(234,'>');assert(song()->e[0].b==100);
    call(226,'U');assert(song()->e[0].b==96);
    corrupt=1;call(234,'W');assert(s->changed);
    corrupt=used=0;call(226,'W');assert(!s->changed&&used==34);
    call(234,'N');call(226,9);call(234,155);assert(song()->n==2);
    call(226,9);disk[0]=0;call(234,155);assert(song()->n==2&&s->browser);
    call(226,9);call(234,' ');clock_us=125000;studio_tick();studio_tick();
    assert(!s->playing);call(226,27);assert(!s&&p[5]==4);
    call(235,'?');call(227,155);assert(song()->e[0].st==153);
    call(235,'=');call(227,'*');call(235,155);call(227,'*');call(235,155);
    capture();
    int events=song()->n;
    call(227,'H');assert(s->g.wide&&song()->n==events);capture();
    call(227,'H');assert(s->g.wide); // SIO retry
    call(235,'H');assert(!s->g.wide&&song()->n==events);
    call(235,27);assert(s&&p[4]==20);call(235,27);assert(s);call(227,27);assert(!s);call(236,'?');call(228,'R');
    memcpy(input,(uint8_t[]){9,149,60,80},4);studio_tick();clock_us+=250000;
    call(236,'X');assert(song()->n==2&&song()->e[0].st==144&&song()->e[1].t==240);
    tuh_hid_mount_cb(1,0,NULL,0);s->g.mouse.status.X=150;s->g.mouse.status.Y=106;
    tuh_hid_report_received_cb(1,0,(uint8_t[]){1,0,0},3);
    call(228,0);assert(s->controls[0]==0);capture();
    clock_us+=6000000;studio_poll();assert(!s);
    call(237,'?');tuh_hid_mount_cb(1,0,NULL,0);call(229,0);capture();
    assert(uiHit(&s->g,360,180)==GUI_KNOB);
    s->g.mouse.status.X=100;s->g.mouse.status.Y=163;
    tuh_hid_report_received_cb(1,0,(uint8_t[]){1,0,0},3);
    clock_us+=17000;studio_worker();assert(s->demo.value!=80);
    tuh_hid_umount_cb(1,0);clock_us+=17000;studio_worker();assert(!s->g.capture);
    call(237,'I');assert(s->demo.modal&&s->g.count==1);
    call(229,155);assert(!s->demo.modal);
    call(237,27);assert(!s);
    // Two tracks, tempo, running status, zero-velocity release, opaque SysEx.
    static const uint8_t smf[]={77,84,104,100,0,0,0,6,0,1,0,2,0,96,
        77,84,114,107,0,0,0,11,0,255,81,3,7,161,32,0,255,47,0,
        77,84,114,107,0,0,0,16,0,144,63,1,96,63,0,0,240,2,125,247,0,255,47,0};
    Song *a=ram.banks,*b=a+1;memcpy(a->raw,smf,sizeof smf);
    for(unsigned i=0;i<sizeof smf;i++)assert(!decode(a,i));
    assert(decode(a,sizeof smf)&&a->n==4&&partner(a,1)==2);
    assert(decode(b,encode(a,b->raw))&&b->n==4&&b->end==96);
    for(unsigned i=0;i<sizeof smf;i++)for(int v=0;v<256;v++){
        memcpy(a->raw,smf,sizeof smf);a->raw[i]=v;
        if(decode(a,sizeof smf))assert(decode(b,encode(a,b->raw)));
    }
    printf("PASS Studio %zu bytes, PD1, HID, SMF, SD fault injection, DIN, four views\n",sizeof ram);
}
