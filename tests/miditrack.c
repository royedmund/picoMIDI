#define STUDIO_HOST
#include "../studio/studio.c"
static uint8_t packet[64];
static unsigned phase;
static unsigned service=PD_TRACK;
static void key(int k){
    phase^=8;
    assert(studio_request(service|phase,k,packet));
    assert(packet[3]==service);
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
    assert(studio_request(service|phase,0,packet));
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
    // Exercise real save and open actions across three independent clients.
    sent=used=corrupt=0;key('?');click(546,115);
    assert(s->track.device[0]==1);
    for(int i=2;i<=4;i++){key('!');assert(s->track.device[0]==i);}
    assert(!s->changed&&!song()->n&&s->track.channel[0]==0);
    Event events[]={{0,0x90,36,80,0},{0,0x90,64,91,1},{0,0x99,38,77,7},
        {0,0x99,36,110,7},{0,0xb9,7,55,7},{0,0xc2,9,0,2},
        {6,0x80,36,0,0},{6,0x80,64,0,1},{6,0x89,38,0,7},{6,0x89,36,0,7}};
    for(unsigned i=0;i<sizeof events/sizeof *events;i++)insert_event(song(),events[i]);
    key('W');key(27);
    service=PD_BEAT;key('?');key(9);key(155);
    assert(song()->n==10&&find_note()>=0);
    key('3');key(155);assert(song()->n==12);
    used=0;key('W');assert(disk[9]==1&&disk[11]==16);key(27);
    service=PD_EDITOR;key('?');key(9);key(155);assert(song()->n==12);
    key('>');used=0;key('W');key(27);
    service=PD_TRACK;key('?');key(9);key(155);
    assert(song()->n==12&&s->track.channel[7]==9&&s->track.channel[1]==0);
    events[0].b=84;
    for(unsigned i=0;i<sizeof events/sizeof *events;i++){
        int j=0;while(j<song()->n&&memcmp(&events[i],song()->e+j,sizeof(Event)))j++;
        assert(j<song()->n);
    }
    int snare=0;
    for(int i=0;i<song()->n;i++){
        Event e=song()->e[i];
        if(e.st==0x99&&e.a==40&&e.tr==7&&partner(song(),i)>=0)snare++;
    }
    assert(snare==1);key(27);
    puts("PASS device labels and MIDITrack -> MIDIBEAT -> MIDIEDIT -> MIDITrack");
    puts("PASS MIDITrack PD1, mouse, overdub, punch, loop, clock, SMF tracks and limits");
}
