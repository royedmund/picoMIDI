// Run the complete PD1 service with a captured UART and simulated SD.
#define STUDIO_HOST
#include "../studio/studio.c"
static uint8_t packet[64];
static void key(int k){
    static unsigned phase;
    phase^=8;
    assert(studio_request(PD_BEAT|phase,k,packet));
}
static void din(int st,int pitch,int vel){
    memcpy(input,(uint8_t[]){st>>4,st,pitch,vel},4);
    studio_tick();
}
int main(void){
    const int expected[]={36,39,40,42,45,46,50,51};
    key('?');
    for(int i=0;i<8;i++){
        key('1'+i);key(155);
        assert(s->pitch==expected[i]&&s->ch==9);
        assert(song()->e[i].st==0x99&&song()->e[i].a==expected[i]);
    }
    key('=');assert(s->sel==7);
    for(const char *k="BCOPFV";*k;k++)key(*k);
    assert(song()->n==16&&s->ch==9);
    key('W');assert(!s->changed);key('N');key(9);key(155);
    assert(song()->n==16);
    key(' ');clock_us+=130000;studio_tick();studio_tick();key('X');
    key('N');key('R');
    din(0x90,36,90);din(0x99,38,80);din(0xb9,74,80);din(0xc9,10,0);
    assert(!song()->n);
    din(0x99,40,100);clock_us+=5000;din(0x89,40,0);key('X');
    assert(song()->n==2&&song()->e[0].a==40);
    insert_event(song(),(Event){0,0x90,36,50,0});
    insert_event(song(),(Event){0,0x99,38,80,0});
    assert(rd_import(song())&&song()->n==3);
    key('M');key(27);key(27);
    assert(!s&&sent%3==0);
    unsigned mask=0;
    for(int i=0;i<sent;i+=3){
        int st=output[i],p=output[i+1];
        if(st==0xb9){assert(p==123&&!output[i+2]);continue;}
        assert((st==0x99||st==0x89)&&lane(p)>=0);
        if(st==0x99)mask|=1u<<lane(p);
    }
    assert(mask==255);
    // A mixed file retains all 15 GM channels, even when a melodic
    // note happens to share a drum number. Unsupported kit data is lost.
    sent=used=0;key('?');
    for(int c=0;c<16;c++)if(c!=9){
        insert_event(song(),(Event){0,192+c,5,0,0});
        insert_event(song(),(Event){0,176+c,7,86,0});
        insert_event(song(),(Event){0,144+c,36,70,0});
        insert_event(song(),(Event){48,128+c,36,0,0});
    }
    insert_event(song(),(Event){0,0x99,38,80,0});
    insert_event(song(),(Event){0,0xc9,2,0,0});
    key('W');key('N');key(127);key(155);
    assert(song()->n==60&&s->ch==9&&find_note()<0);
    key('1');key(155);assert(song()->n==62);
    used=0;key('W');key('N');key(9);key(155);
    assert(song()->n==62&&find_note()>=0);
    key('M');key(' ');studio_tick();
    assert(s->backing==0xfdff);
    for(int i=0;i<8;i++)assert(!s->bars[i]);
    key('X');key(27);
    unsigned pc=0,vol=0,on=0,offmask=0;
    for(int i=0;i<sent;){
        int st=output[i++],v=output[i++],ch=st&15;
        int b=length_of(st)==2?output[i++]:0;
        assert(i<=sent);
        if(ch==9){assert(st==0xb9&&v==123&&!b);continue;}
        if(st>>4==12&&v==5)pc|=1u<<ch;
        if(st>>4==11&&v==7&&b==86)vol|=1u<<ch;
        if(st>>4==9&&v==36&&b==70)on|=1u<<ch;
        if(st>>4==11&&v==123&&!b)offmask|=1u<<ch;
    }
    assert(pc==0xfdff&&vol==pc&&on==pc&&offmask==pc);
    puts("PASS 15 GM backing channels, SD round trip, kit-only mute and stop");
    puts("PASS RD-6 all eight voices, DIN isolation, SD, capture and transport");
}
