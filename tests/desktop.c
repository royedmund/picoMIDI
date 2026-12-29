#define STUDIO_HOST
#include "../studio/studio.c"
static uiKeypad memory;
static bool released;
static uiKeypad *pad_memory(void){return &memory;}
static uint32_t *pad_frame(bool *b){*b=true;released=false;return video;}
static void pad_release(void){released=true;}
#undef STUDIO_HOST
#include "../studio/keypad.inc"
static uint8_t packet[64];
static void click(int x,int y){
    uiHost->status.X=x;uiHost->status.Y=y;
    uiPost(uiHost,UIEVT_MOUSEBUTTONDOWN,1);
    uiPost(uiHost,UIEVT_MOUSEBUTTONUP,1);
}
static void snapshot(const char *name){
#ifdef CAPTURE
    FILE *f=fopen(name,"wb");assert(f);
    fwrite(video,sizeof video,1,f);fclose(f);
#else
    (void)name;
#endif
}
int main(void){
    assert(studio_request(238,'?',packet));
    assert(uiHit(&s->g,40,100)==CHOICE);
    snapshot("DESK");
    click(160,60);clock_us+=17000;studio_worker();
    assert(s->desk.index==10);
    click(540,430);clock_us+=17000;studio_worker();
    assert(studio_request(230,0,packet));
    assert(!studio_active()&&packet[5]==4&&packet[6]==11&&packet[7]==244);
    for(int i=0;i<APP_COUNT;i++){
        uiDesktop d={0};deskKey(&d,CHOICE+i);deskKey(&d,155);
        if(i==19||i==43){assert(!d.launch&&d.confirm);deskKey(&d,155);}
        assert(d.launch==i+1);
    }
    assert(studio_request(238,'?',packet));assert(studio_request(230,27,packet));
    assert(!packet[6]&&!s);
    static uint32_t original[600*80];
    memcpy(original,video,sizeof video);
    pad_reply(4,packet);assert(pad&&pad->g.count==52);
    snapshot("PANEL");
    tuh_hid_mount_cb(1,0,NULL,0);
    click(335,14);clock_us+=2000;pad_idle();
    for(int i=0;i<2;i++){
        pad_reply(4,packet);
        assert(packet[5]==4&&packet[6]==10&&packet[7]==245);
    }
    pad_reply(0,packet);assert(released&&!uiHost&&!memcmp(video,original,sizeof video));
    pad_reply(6,packet);clock_us+=1600000;pad_idle();
    assert(!pad&&released&&!memcmp(video,original,sizeof video));
    puts("PASS desktop selection, guarded actions, pad clicks, retry, restore and timeout");
}
