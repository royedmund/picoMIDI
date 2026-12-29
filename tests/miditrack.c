#define STUDIO_HOST
#include "../studio/studio.c"
static uint8_t packet[64];
static unsigned phase;
static void key(int k){
    phase^=8;
    assert(studio_request(PD_TRACK|phase,k,packet));
    assert(packet[3]==PD_TRACK);
}
static void din(int st,int a,int b){
    memcpy(input,(uint8_t[]){st==242?3:st>>4,st,a,b},4);
    studio_tick();
}
static void click(int x,int y){
    uiHost->status.X=x;uiHost->status.Y=y;
    uiPost(uiHost,UIEVT_MOUSEBUTTONDOWN,1);
    uiPost(uiHost,UIEVT_MOUSEBUTTONUP,1);
    key(0);
}
int main(void){
    uiDesktop d={.index=9};deskKey(&d,'=');assert(d.index==44);
    deskKey(&d,155);assert(d.launch==45);
    key('?');assert(song()->ppq==24&&s->g.count<=52);
    click(15,114);assert(s->sel==1);
    click(80,114);assert(s->mute==2);key('M');
    click(550,290);assert(song()->n==2&&s->cursor==6);
    assert(studio_request(PD_TRACK|phase,0,packet));
    key('0');key('-');key('C');key('A');key(155);
    assert(song()->n==4&&song()->e[1].st==145);
    key('8');key('=');key('8');assert(song()->e[1].tr==1);
    key('U');assert(!song()->e[1].tr);
    key('T');assert(song()->e[0].a==61);key('U');
    key('W');assert(!s->changed&&disk[9]==1&&disk[11]==16);
    key('N');key(127);key(155);
    assert(song()->n==4&&song()->e[0].tr==0&&song()->e[1].tr==1);
    key('0');key('S');key(' ');assert(s->bars[0]&&!s->bars[1]);
    clock_us+=125000;studio_tick();assert(!s->playing);key('S');
    key('=');key('F');key('R');din(176,7,80);din(144,64,99);
    clock_us+=75000;studio_tick();key('X');
    assert(song()->n==6&&!s->voices&&song()->e[2].st==145);
    key('Q');key('U');key('U');
    key('0');key('*');key('I');key('*');key('O');key('0');key('P');
    key('R');din(144,70,88);assert(song()->n==6);
    clock_us+=125000;studio_tick();din(144,70,88);
    clock_us+=125000;studio_tick();assert(song()->n==8&&!s->record&&song()->end==12);
    key('L');key(' ');clock_us+=150000;studio_tick();assert(s->play==7);
    key('X');key('L');key('Y');key('Y');key(' ');
    assert(s->track.waiting);din(242,1,0);din(251,0,0);
    din(248,0,0);assert(s->play==7);din(252,0,0);assert(!s->playing);
    key('Y');key('0');key('7');
    corrupt=1;key(9);key(155);key(155);assert(song()->n==8&&s->changed);
    key(9);key(27);assert(s);key(27);assert(!s);
    key('?');click(56,433);assert(song()->n==2&&song()->e[0].t==6);
    click(56,433);assert(s->cursor==6);key('D');assert(!song()->n);
    key('N');key('N');key('R');song()->n=MAX_EVENTS-2;din(144,60,100);din(144,62,100);
    assert(!s->record&&song()->n==MAX_EVENTS&&off(song()->e[MAX_EVENTS-1]));
    key(27);key(27);
    sent=0;key('?');key('M');key('1');key('1');key('M');key('4');
    assert(s->mute==1);key('M');key('G');key('G');key('G');
    assert(mt_step()==24);key(155);key('0');key('Y');sent=0;key(' ');
    clock_us+=500000;studio_tick();studio_tick();
    int ticks=0;
    for(int i=0;i<sent;i++)if(output[i]==248)ticks++;
    assert(ticks==24&&!s->playing);
    key('>');key('>');assert(s->track.bpm==121);
    int n=mt_encode(song(),other()->raw);assert(n>0&&decode(other(),n)&&other()->n==3);
    key('U');assert(s->tempo==500000);
    key(27);key(27);
    puts("PASS MIDITrack PD1, mouse, overdub, punch, loop, clock, SMF tracks and limits");
}
