// Axiom 25 (Advanced). Translate gestures before the recorder sees them.
// Yamaha FB-01 service manual, receive format 2 and parameter lists 1, 5, 6.
static void action(int);
typedef struct {const char *name;int address,max,offset;} FbField;
static const char *const fb_pages[]={"Perform","Instrument","Modulation","FM voice"};
static const FbField fb_fields[4][8]={
    {{"Part",-1,7,1},{"Bank",4,6,1},{"Voice",5,47,1},{"Level",8,127,0},
     {"Pan",9,127,0},{"Detune",6,127,-64},{"Octave",7,4,-2},{"Bend range",12,12,0}},
    {{"Low key",3,127,0},{"High key",2,127,0},{"Mono",13,1,0},{"Portamento",11,127,0},
     {"PM source",14,4,0},{"LFO enable",10,1,0},{"Bend range",12,12,0},{"Level",8,127,0}},
    {{"LFO speed",16,127,0},{"AM depth",17,127,0},{"PM depth",18,127,0},{"Wave",19,3,0},
     {"Load LFO",20,1,0},{"Sync",21,1,0},{"AM sense",22,3,0},{"PM sense",23,7,0}},
    {{"OP1 TL",0x50,127,0},{"OP2 TL",0x58,127,0},{"OP3 TL",0x60,127,0},{"OP4 TL",0x68,127,0},
     {"OP mask",0x4b,15,0},{"Transpose",0x4f,127,-64},{"Pan",9,127,0},{"Level",8,127,0}}
};
static const char *const fb_buttons[]={"Loop","Rewind","Forward","Stop","Play","Record"};
static void fb_init(void){
    for(int i=0;i<8;i++){
        s->fb.map[i]=16+i;
        s->fb.map[14+i]=(9<<7)+36+i;
    }
    for(int i=0;i<6;i++)s->fb.map[8+i]=80+i;
}
static int fb_raw(int i){
    return s->fb.raw[s->fb.part][s->fb.page][i];
}
static int fb_scale(int raw,int max){return (raw*max+63)/127;}
static void fb_value(char *v,int i){
    FbField f=fb_fields[s->fb.page][i];
    if(f.address<0)snprintf(v,8,"%d",1+s->fb.part);
    else if(s->fb.known[s->fb.part][s->fb.page]&(1<<i))
        snprintf(v,8,"%d",fb_scale(fb_raw(i),f.max)+f.offset);
    else strcpy(v,"--");
}
// The only producer is core 1. Reserve the whole frame before writing F0.
static bool fb_send(int part,int addr,int val){
    uint8_t data[]={0xf0,0x43,0x75,0,0x18+part,addr,val,0xf7,0xf7};
    int n=8;
    if(addr>=64){data[6]=val&15;data[7]=(val>>4)&15;n++;}
    if(((s->tail-s->head-1)&511)<n){message("DIN busy - retry edit");return false;}
    for(int i=0;i<n;i++){s->fifo[s->head]=data[i];s->head=(s->head+1)&511;}
    return true;
}
static void fb_set(int i,int raw){
    FbField f=fb_fields[s->fb.page][i];
    int v=fb_scale(raw,f.max),part=s->fb.part;
    s->slider=i;s->dirty=true;
    if(f.address<0){
        if(s->fb.sustain){message("Release pedal before part change");return;}
        s->fb.part=v;
        message("Keys follow selected part");
        return;
    }
    if(f.address==6||f.address==0x4f)v=(v-64)&(f.address==6?127:255);
    if(f.address==0x4b)v<<=3;
    if(!fb_send(part,f.address,v))return;
    if(f.address==4||f.address==5){
        s->fb.known[part][2]=s->fb.known[part][3]=0;
        if(f.address==4)s->fb.known[part][0]&=~4;
    }
    for(int p=0;p<4;p++)for(int j=0;j<8;j++)if(fb_fields[p][j].address==f.address){
        s->fb.raw[part][p][j]=raw;s->fb.known[part][p]|=1<<j;
    }
    message("Edit sent / no readback");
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
        // Reflect the emitted preset on every page, without claiming readback.
        s->fb.raw[i][0][1]=((bank[i]-1)*127+3)/6;
        s->fb.raw[i][0][2]=((voice[i]-1)*127+23)/47;
        s->fb.raw[i][0][3]=s->fb.raw[i][1][7]=s->fb.raw[i][3][7]=96;
        s->fb.raw[i][0][4]=s->fb.raw[i][3][6]=64;
        s->fb.raw[i][1][1]=127;
        s->fb.known[i][0]=0x1e;s->fb.known[i][1]=0x83;s->fb.known[i][3]=0xc0;
    }
    s->slider=0;
    s->fb.kit=true;s->fb.part=s->fb.page=0;
    message("Kit sent / keys 1, pads 2-5");
}
static bool fb_action(int k,int previous){
    if(k=='T'&&!s->playing&&!s->record){
        stop();s->fb.learn=s->fb.learn?0:1;
        message(s->fb.learn?"Teach one control at a time":"Learn cancelled");return true;
    }
    if(s->fb.learn)return true;
    if(k=='G'&&!s->playing&&!s->record){
        if(previous=='G')fb_kit();
        else{s->confirm='G';message("G again replaces current FB setup");}
        return true;
    }
    if(k=='J'||k=='K'){s->fb.page=(s->fb.page+(k=='J'?3:1))%4;s->slider=0;return true;}
    if(k=='B'||k=='C'){
        if(s->fb.sustain){message("Release pedal before part change");return true;}
        s->fb.part=(s->fb.part+(k=='B'?7:1))%8;return true;}
    if(k=='O'||k=='P'){
        s->fb.page=0;
        int v=fb_scale(fb_raw(2),47);
        fb_set(2,((v+(k=='O'?47:1))%48*127+23)/47);return true;
    }
    if(k>='1'&&k<='8'){s->slider=k-'1';return true;}
    if(k=='<'||k=='>'){
        int i=s->slider,m=fb_fields[s->fb.page][i].max;
        int v=(!i&&!s->fb.page)?s->fb.part:fb_scale(fb_raw(i),m);
        fb_set(i,(clamp(v+(k=='<'?-1:1),0,m)*127+m/2)/m);return true;
    }
    return k!=NEW_SONG&&k!=FILES&&k!=SAVE_COPY&&k!=UNDO&&k!=PLAY&&k!=RECORD;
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
        action("LJKX R"[i-8]);return;
    }
    switch(b[2]){
    case 1:action(STOP);break;
    case 2:if(!s->playing&&!s->record)action(PLAY);break;
    case 4:action('K');break;
    case 5:action('J');break;
    case 6:action(RECORD);break;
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
            else if(e->b)action("LJKX R"[i-8]);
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

// Core 0, only while core 1 waits on a PD1 request. Alternate two files
// so an interrupted write cannot destroy the last valid controller map.
typedef struct {
    uint32_t magic,serial;
    uint16_t map[22];
    uint32_t check;
} FbProfile;
_Static_assert(sizeof(FbProfile)==56,"FB map size");
static const char *const fb_path[]={"0:/AXFB01A.CFG","0:/AXFB01B.CFG"};
static uint32_t fb_check(const FbProfile *p){
    const uint8_t *bytes=(const uint8_t*)p;
    uint32_t h=2166136261u;
    for(unsigned i=0;i<52;i++)h=(h^bytes[i])*16777619u;
    return h;
}
static bool fb_read(int slot,FbProfile *p){
    FIL *f=&s->files.f;
    if(f_open(f,fb_path[slot],FA_READ)!=FR_OK)return false;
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
    if(f_open(f,fb_path[slot],FA_CREATE_ALWAYS|FA_WRITE)!=FR_OK)return false;
    UINT n=0;
    bool ok=f_write(f,&next,sizeof next,&n)==FR_OK&&n==sizeof next&&f_sync(f)==FR_OK;
    return f_close(f)==FR_OK&&ok&&fb_read(slot,&a)&&!memcmp(&a,&next,sizeof a);
}
