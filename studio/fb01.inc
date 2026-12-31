// Axiom 25 (Advanced). Direct live DIN routing, independent of the song transport.
// Yamaha FB-01 service manual, receive format 2 and parameter lists 1, 5, 6.
static void action(int);
typedef struct {const char *name;int address,max,offset;} FbField;
static const char *const fb_pages[]={"Perform","Pad mixer"};
static const FbField fb_fields[2][8]={
    {{"Part",-1,4,1},{"Bank",4,6,1},{"Voice",5,47,1},{"Level",8,127,0},
     {"Pan",9,127,0},{"Detune",6,127,-64},{"Octave",7,4,-2},{"Bend range",12,12,0}},
    {{"Elec level",8,127,0},{"Snare vol",8,127,0},{"Tom level",8,127,0},{"Cymbal vol",8,127,0},
     {"Elec pan",9,127,0},{"Snare pan",9,127,0},{"Tom pan",9,127,0},{"Cymbal pan",9,127,0}}
};
// Physical order from Loop through the red button.
static const char fb_keys[]="KOPXBC";
static int fb_target(int i){return s->fb.page?1+i%4:s->fb.part;}
static int fb_index(int i){return s->fb.page?3+i/4:i;}
static const char *const fb_buttons[]={"Loop","Rewind","Forward","Stop","Play","Record"};
static void fb_init(void){
    s->fb.lcd=true;
    for(int i=0;i<8;i++){
        s->fb.map[i]=16+i;
        s->fb.map[14+i]=(9<<7)+36+i;
    }
    for(int i=0;i<6;i++)s->fb.map[8+i]=80+i;
}
static int fb_raw(int i){
    if(!s->fb.page&&!i)return (s->fb.part*127+2)/4;
    return s->fb.raw[fb_target(i)][fb_index(i)];
}
static int fb_scale(int raw,int max){return (raw*max+63)/127;}
static void fb_value(char *v,int i){
    FbField f=fb_fields[s->fb.page][i];
    if(f.address<0)snprintf(v,8,"%d",1+s->fb.part);
    else if(s->fb.known[fb_target(i)]&(1<<fb_index(i)))
        snprintf(v,8,"%d",fb_scale(fb_raw(i),f.max)+f.offset);
    else strcpy(v,"--");
}
// The only producer is core 1. Reserve the whole frame before writing F0.
static bool fb_send(int part,int addr,int val){
    uint8_t data[]={0xf0,0x43,0x75,0,0x18+part,addr,val,0xf7,0xf7};
    int n=8;
    if(addr>=64){data[6]=val&15;data[7]=(val>>4)&15;n++;}
    if(((s->tail-s->head-1)&511)<n){message("DIN busy - retry");return false;}
    for(int i=0;i<n;i++){s->fifo[s->head]=data[i];s->head=(s->head+1)&511;}
    return true;
}
// Yamaha service manual list 6. Use only the volatile instrument 1
// voice name. Coalesce gestures and send one character per idle interval.
static void fb_label(int part,int index,int value){
    static const char *const tag[]={"PRT","BNK","VOX","VOL","PAN","DET","OCT","BND"};
    snprintf(s->fb.label,sizeof s->fb.label,"%d%.3s%3d",part+1,tag[index],clamp(value,-99,127));
    s->fb.pos=0;s->fb.due=time_us_64()+90000;
}
static void fb_set(int i,int raw){
    FbField f=fb_fields[s->fb.page][i];
    int v=fb_scale(raw,f.max),part=fb_target(i),idx=fb_index(i);
    s->slider=i;s->dirty=true;
    if(f.address<0){
        if(s->fb.sustain){message("Release pedal before part change");return;}
        s->fb.part=v;fb_label(v,0,v+1);
        message("Keys follow selected part");return;
    }
    if(!fb_send(part,f.address,idx==5?((v-64)&127):v))return;
    if(idx==1)s->fb.known[part]&=~4;
    s->fb.raw[part][idx]=raw;s->fb.known[part]|=1<<idx;
    fb_label(part,idx,v+f.offset);
    message("Sent to FB-01");
}
static void fb_kit(void){
    // 96 bytes panic + 8 deallocations + 5 * 8 edits = 480 bytes.
    if(s->head!=s->tail||s->pending){message("DIN busy - retry kit");return;}
    stop();
    const int bank[]={3,6,3,3,3},voice[]={1,42,43,45,44};
    memset(s->fb.known,0,sizeof s->fb.known);
    memset(s->fb.raw,0,sizeof s->fb.raw);
    for(int i=7;i>=0;i--)fb_send(i,0,0);
    for(int i=0;i<5;i++){
        fb_send(i,1,i);fb_send(i,2,127);fb_send(i,3,0);
        fb_send(i,4,bank[i]-1);fb_send(i,5,voice[i]-1);
        fb_send(i,8,96);fb_send(i,9,64);fb_send(i,0,i?1:4);
        s->fb.raw[i][1]=((bank[i]-1)*127+3)/6;
        s->fb.raw[i][2]=((voice[i]-1)*127+23)/47;
        s->fb.raw[i][3]=96;s->fb.raw[i][4]=64;
        s->fb.known[i]=0x1e;
    }
    s->fb.pos=7;
    s->slider=0;
    s->fb.kit=true;s->fb.part=s->fb.page=0;
    message("Kit sent / keys 1, pads 2-5");
}
static void fb_action(int k,int previous){
    if(k=='X'){stop();message("All notes off");return;}
    if(k=='T'){
        stop();s->fb.learn=s->fb.learn?0:1;
        message(s->fb.learn?"Teach one control at a time":"Learn cancelled");return;
    }
    if(s->fb.learn)return;
    if(k=='Y'){
        s->fb.lcd=!s->fb.lcd;s->fb.pos=7;
        message(s->fb.lcd?"LCD labels on":"LCD labels off / reselect voice to reset name");return;
    }
    if(k=='G'){
        if(previous=='G')fb_kit();
        else{s->confirm='G';message("G again replaces current FB setup");}
    }else if(k=='J'||k=='K'){
        s->fb.page^=1;s->slider=0;message(fb_pages[s->fb.page]);
    }else if(k=='B'||k=='C'){
        s->fb.page=0;fb_set(0,((s->fb.part+(k=='B'?4:1))%5*127+2)/4);
    }else if(k=='O'||k=='P'){
        s->fb.page=0;
        int v=fb_scale(fb_raw(2),47);
        fb_set(2,((v+(k=='O'?47:1))%48*127+23)/47);
    }else if(k>='1'&&k<='8')s->slider=k-'1';
    else if(k=='<'||k=='>'){
        int i=s->slider,m=fb_fields[s->fb.page][i].max;
        int v=fb_scale(fb_raw(i),m);
        fb_set(i,(clamp(v+(k=='<'?-1:1),0,m)*127+m/2)/m);
    }
}
// Channels and numbers occupy 11 bits. Reserve bit 11 for MMC
// transport messages and bit 12 for pads programmed as switches.
static void fb_learn(int id){
    int j=s->fb.learn-1;
    for(int i=0;i<j;i++){
        int prev=s->fb.candidate[i];
        if(i>=14&&prev<2048)prev|=8192; // distinguish notes from CC
        int key=j>=14&&id<2048?id|8192:id;
        if((prev&~4096)==(key&~4096))return;
    }
    s->fb.candidate[j]=id;s->dirty=true;
    if(++s->fb.learn==23){
        memcpy(s->fb.map,s->fb.candidate,sizeof s->fb.map);
        s->fb.learn=0;s->fb.save=true;message("Saving control map");
    }
}
// din_receive splits universal real-time MMC into two triplets.
// Interleaved clock bytes are ignored. Never forward unknown SysEx.
static void fb_mmc(const uint8_t *b){
    bool prefix=s->fb.mmc;
    s->fb.mmc=b[0]==4&&b[1]==240&&b[2]==127;
    if(!prefix||b[0]!=7||b[1]!=6||b[3]!=247||s->browser)return;
    if(s->fb.learn){
        if(s->fb.learn>=9&&s->fb.learn<=14)fb_learn(2048+b[2]);
        return;
    }
    for(int i=8;i<14;i++)if(s->fb.map[i]==2048+b[2]){
        action(fb_keys[i-8]);return;
    }
    switch(b[2]){
    case 1:action(STOP);break;
    case 2:action('B');break;
    case 4:action('P');break;
    case 5:action('O');break;
    case 6:action('C');break;
    }
}
static bool fb_input(Event *e){
    if(e->a>=128||e->b>=128)return false;
    int type=e->st>>4,id=((e->st&15)<<7)|e->a;
    if(s->browser)return false;
    if(s->fb.learn){
        int j=s->fb.learn-1;
        if(j<14){
            if(type==11&&(j<8||e->b))fb_learn(id);
        }else if(note(*e))fb_learn(id);
        else if(type==11&&e->b)fb_learn(4096+id);
        return false;
    }
    if(type==11){
        for(int i=0;i<14;i++)if(s->fb.map[i]==id){
            if(i<8)fb_set(i,e->b);
            else if(e->b)action(fb_keys[i-8]);
            return false;
        }
    }
    if(type==12&&(e->st&15)==0){
        s->fb.page=0;fb_set(2,((e->a%48)*127+23)/47);return false;
    }
    if(type==8||type==9||type==10||type==11){
        if(type==11)id|=4096;
        for(int i=0;i<8;i++)if(id==s->fb.map[14+i]){
            if(type==11)type=e->b?9:8;
            if(type==9&&e->b){s->fb.pad=14+i;s->dirty=true;}
            e->st=(type<<4)+1+i%4;e->a=i<4?48:60;
            return true;
        }
    }
    if((e->st&15)!=0)return false;
    int ch=s->fb.part;
    if(note(*e))s->held[e->a]=ch;
    if(off(*e)||type==10)ch=s->held[e->a];
    if(type==11&&e->a==64)s->fb.sustain=e->b>=64;
    e->st=(type<<4)|ch;
    return true;
}

static void fb_tick(uint64_t now){
    if(midiAvailable()){
        uint8_t b[64];uint16_t n=0;
        din_receive(b,&n);
        for(int i=0;i<n;i+=4){
            if(b[i]<15)fb_mmc(b+i);
            if(b[i]<8||b[i]>14)continue;
            Event e={0,b[i+1],b[i+2],b[i+3],0};
            if(fb_input(&e))emit(e.st,e.a,e.b);
        }
    }
    if(s->fb.lcd&&s->fb.pos<7&&now>=s->fb.due&&s->head==s->tail&&!s->pending){
        int j=s->fb.pos;
        if(fb_send(0,0x40+j,s->fb.label[j]))s->fb.pos++;
        s->fb.due=now+6000;
    }
}

// Core 0, only while core 1 waits on a PD1 request. Alternate two files
// so an interrupted write cannot destroy the last valid controller map.
typedef struct {
    uint32_t magic,serial;
    uint16_t map[22];
    uint32_t check;
} FbProfile;
_Static_assert(sizeof(FbProfile)==56,"FB map size");
static const char *fb_path(int slot){
    if(s->sc)return slot?"0:/AXSC55B.CFG":"0:/AXSC55A.CFG";
    return slot?"0:/AXFB01B.CFG":"0:/AXFB01A.CFG";
}
static uint32_t fb_check(const FbProfile *p){
    const uint8_t *bytes=(const uint8_t*)p;
    uint32_t h=2166136261u;
    for(unsigned i=0;i<52;i++)h=(h^bytes[i])*16777619u;
    return h;
}
static bool fb_read(int slot,FbProfile *p){
    FIL *f=&s->files.f;
    if(f_open(f,fb_path(slot),FA_READ)!=FR_OK)return false;
    UINT n=0;
    bool ok=f_size(f)==sizeof *p&&f_read(f,p,sizeof *p,&n)==FR_OK&&n==sizeof *p;
    if(f_close(f)!=FR_OK||!ok||p->magic!=0x31424641||p->check!=fb_check(p))return false;
    for(int i=0;i<22;i++){
        int v=p->map[i];
        if(v>2047&&!(i>=8&&i<14&&v<2176)&&!(i>=14&&v>=4096&&v<6144))return false;
        for(int j=i<14?0:14;j<i;j++)if(p->map[i]==p->map[j])return false;
    }
    return true;
}
static bool fb_profile(bool save){
    FbProfile a,b;
    bool first=fb_read(0,&a),second=fb_read(1,&b);
    int active=second&&(!first||(int32_t)(b.serial-a.serial)>0);
    FbProfile *last=active?&b:&a;
    if(!save){
        if(!first&&!second)return false;
        memcpy(s->fb.map,last->map,sizeof last->map);
        return true;
    }
    int slot=(first||second)?1-active:0;
    FbProfile next={.magic=0x31424641,.serial=(first||second)?last->serial+1:1};
    memcpy(next.map,s->fb.map,sizeof next.map);
    next.check=fb_check(&next);
    FIL *f=&s->files.f;
    if(f_open(f,fb_path(slot),FA_CREATE_ALWAYS|FA_WRITE)!=FR_OK)return false;
    UINT n=0;
    bool ok=f_write(f,&next,sizeof next,&n)==FR_OK&&n==sizeof next&&f_sync(f)==FR_OK;
    return f_close(f)==FR_OK&&ok&&fb_read(slot,&a)&&!memcmp(&a,&next,sizeof a);
}
