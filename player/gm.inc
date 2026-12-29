// VGAGM owns one DIN endpoint. Only core 0 changes mappings, while stopped.
// The MIDI core publishes activity without doing any SD or video work.
#include "din.h"
static const U gaia_key[]={0x41,0x41,2,0,0};
static const U sc55_key[]={0x7d,0,0,0,1}; // local selector only, never sent
static const U gm_key[]={0x7d,0,0,0,0}; // local fallback, stored under GM
static U model[7],model_len,unit,revision[4],synth,dest[16],cursor;
static unsigned muted,track,tracks;
static bool generic,automatic,searching,awaiting,session,gaia,sc55;
static _Atomic bool gm_stream;
static _Atomic U peak[16],patch[16];
static uint32_t expires;
static char root[48],song[33],message[41],identity[24];
static const Profile *device;
static const char gm_default[]=
 "GENERAL MIDI\nmodule\n16 channels / drums on 10\nProgram, volume, pan, sustain, bend\nGM System On (manual)\nFFFF\n0\nF0 7E 7F 09 01 F7\n";
static const char gaia_default[]=
 "ROLAND GAIA SH-01\nsynth+keyboard\n15 GM2 PCM parts + 1 synth / drums on 10\nSelect synth RX/TX on the GAIA and match with H\nGM2 System On (manual) / Roland model 00 00 41\nFFFF\n0\nF0 7E 7F 09 03 F7\n";
static void report(const char *s){snprintf(message,sizeof message,"%.40s",s);}
static bool directory(const char *p){
    FRESULT rc=f_mkdir(p);
    return rc==FR_OK||rc==FR_EXIST;
}
static bool write_file(const char *path,const void *data,unsigned n,bool fresh){
    static FIL f;UINT put=0;
    if(f_open(&f,path,FA_WRITE|(fresh?FA_CREATE_NEW:FA_CREATE_ALWAYS))!=FR_OK)return false;
    bool ok=f_write(&f,data,n,&put)==FR_OK && put==n;
    return f_close(&f)==FR_OK && ok;
}
// Alternate two records so an interrupted save leaves the prior copy intact.
typedef struct {
    U magic[4],key[7],len,id,rev[4],reserved,map[16],mute[2],sequence,source,check;
} Setup;
static U gen;
static int last;
static U check(const Setup *p){
    U crc=0;
    for(unsigned i=0;i<sizeof(*p)-1;i++){
        crc^=((const U*)p)[i];
        for(int j=0;j<8;j++)crc=(U)((crc<<1)^((crc&128)?7:0));
    }
    return crc;
}
static bool record(int bank,Setup *p){
    static FIL f;char path[56];UINT n=0;
    snprintf(path,sizeof path,"%s.%c",root,'A'+bank);
    if(f_open(&f,path,FA_READ)!=FR_OK)return false;
    bool ok=f_size(&f)==sizeof *p && f_read(&f,p,sizeof *p,&n)==FR_OK && n==sizeof *p;
    if(f_close(&f)!=FR_OK||!ok||memcmp(p->magic,"GM01",4)||p->len!=model_len||
       memcmp(p->key,model,model_len)||p->id>126||p->reserved>16||p->check!=check(p))return false;
    for(int i=0;i<16;i++)if(!p->map[i]||p->map[i]>16)return false;
    return true;
}
static bool save_setup(void){
    Setup p={0},verify;
    memcpy(p.magic,"GM01",4);memcpy(p.key,model,model_len);p.len=model_len;
    p.id=unit;p.reserved=synth;p.source=automatic;
    memcpy(p.rev,revision,4);memcpy(p.map,dest,16);
    p.mute[0]=muted;p.mute[1]=muted>>8;p.sequence=gen+1;p.check=check(&p);
    int bank=last==0?1:0;char path[56];
    snprintf(path,sizeof path,"%s.%c",root,'A'+bank);
    if(!write_file(path,&p,sizeof p,false)||!record(bank,&verify)||memcmp(&p,&verify,sizeof p))return false;
    gen=p.sequence;last=bank;return true;
}
static bool recall(void){
    Setup a,b;
    bool x=record(0,&a),y=record(1,&b);
    if(!x&&!y){last=-1;gen=0;return false;}
    last=y&&(!x||(U)(b.sequence-a.sequence)<128);
    Setup *p=last?&b:&a;
    gen=p->sequence;muted=p->mute[0]+256u*p->mute[1];synth=p->reserved;
    memcpy(dest,p->map,16);
    if(!automatic){unit=p->id;memcpy(revision,p->rev,4);}
    return true;
}
#include "rack.inc"
#include "rd6.inc"
static void gm_note(U s,U a,U b){
    unsigned ch=s&15,op=s&240;
    if(op<128||op>=240||(muted&(1u<<ch)))return;
    if(!rack&&rd.map&&ch==9){
        if((op!=128&&op!=144)||!module[RD])return;
        a=module[RD]->notes[a&127];
        if(a>=128)return;
        if(op==144&&b)peak[ch]=b;
        din_byte(op|(rd.channel-1));din_byte(a);din_byte(b);
        return;
    }
    if(rack&&!translate(ch,op,&a))return;
    if(op==144 && b)peak[ch]=b;
    if(op==192)patch[ch]=a;
    din_byte(op|(dest[ch]-1));din_byte(a);
    if(op!=192&&op!=208)din_byte(b);
}
static void choose(const U *keybytes,int len,const U *reply){
    searching=false;automatic=reply!=NULL;generic=keybytes==gm_key;
    sc55=keybytes==sc55_key;
    gaia=len==5&&!memcmp(keybytes,gaia_key,5);
    model_len=len;memcpy(model,keybytes,len);
    unit=reply?reply[2]:(gaia||sc55)?16:0;
    memset(revision,0,4);if(reply)memcpy(revision,reply+5+len,4);
    char dir[28]="0:/PROFILES/";identity[0]=0;
    for(int i=0;i<len;i++){
        char tmp[5];snprintf(tmp,sizeof tmp,"%02X ",model[i]);strcat(identity,tmp);
        if(i<len-4){tmp[2]=0;strcat(dir,tmp);}
    }
    if(generic){strcpy(dir,"0:/PROFILES/GM");strcpy(identity,"GM");}
    if(sc55){
        strcpy(dir,"0:/PROFILES/SC55");strcpy(identity,"SC-55 GS");
        strcpy(root,"0:/PROFILES/SC55/SC55");
    }else snprintf(root,sizeof root,"%s/%02X%02X%02X%02X",dir,model[len-4],model[len-3],model[len-2],model[len-1]);
    char path[56];snprintf(path,sizeof path,"%s.CFG",root);
    const char *defaults=sc55?SC55_DEFAULT:gaia?gaia_default:gm_default;
    bool writable=directory("0:/PROFILES")&&directory(dir);
    FILINFO fi;
    if(writable && f_stat(path,&fi)==FR_NO_FILE)writable=write_file(path,defaults,strlen(defaults),true);
    cursor=0;extras=0;muted=0;synth=gaia?1:0;
    bool loaded=recall();
    if(rack&&rack_load())loaded=true;
    int slot=load_path(path,model,len,unit);
    device=slot>=0?profile_at(slot):NULL;
    if(!loaded)for(int i=0;i<16;i++){
        dest[i]=device&&device->channel?device->channel:(unsigned)i+1;
        if(device&&!(device->mask&(1u<<i)))muted|=1u<<i;
    }
    if(!device)report("CFG INVALID OR MISSING / GM ROUTING");
    else if(!writable||!(rack?rack_save():save_setup()))report("PROFILE SAVE FAILED / RAM ONLY");
    else if(!reply && generic)report("GM FALLBACK / C SC-55 / G GAIA / S SCAN");
    else if(!gaia && reply && !strcmp(device->name,"GENERAL MIDI"))report("UNKNOWN / GM FALLBACK OR G GAIA");
    else report(loaded?"PROFILE RECALLED":"PROFILE SAVED");
}
// SH-01 implementation pp. 4, 8-9. Request the entire 110-byte System block.
// Accept only a complete DT1 reply with the selected device ID and checksum.
static bool reading;
static U answer[124];
static bool system_ok(unsigned n){
    U prefix[]={240,65,unit,0,0,65,18,1,0,0,0};
    if(n!=122||memcmp(answer,prefix,sizeof prefix)||answer[11+17]>15)return false;
    unsigned sum=0;
    for(unsigned i=7;i<n;i++)sum+=answer[i];
    return !(sum&127);
}
static unsigned bytes,rx_count,errors,notes;
static bool echo;
static const U inquiry[]={240,126,127,6,1,247};
// Independent of the SMF reader, saved routing, and device type.
static unsigned test_step;
static uint32_t test_due;
static const U test_ch[]={0,1,9};
static void tone(bool on){
    unsigned ch=test_ch[test_step-1];
    if(on)peak[ch]=72;
    send((U[]){(on?144:128)|ch,ch==9?36:60,on?72:0},3);
}
static void cancel_test(void){
    if(test_step)tone(false);
    test_step=0;
}
static void gm_end(void){
    rd_stop();rd_open=false;
    cancel_test();
    session=searching=false;
}

static bool received;
static void gm_scan(void){
    while(uart_is_readable(uart1))(void)uart_getc(uart1);
    bytes=0;received=reading=false;searching=true;
    echo=false;send(inquiry,sizeof inquiry);expires=now_ms()+1000;
    report("IDENTITY REQUEST / WAITING FOR REPLY");
}
static void gm_input(U b){
    if(b>=248||received)return;
    if(b==240){bytes=1;answer[0]=b;return;}
    if(!bytes)return;
    if(b==247){
        if(!reading&&bytes==5&&!memcmp(answer,inquiry,5))echo=true;
        if(reading){received=system_ok(bytes);if(!received)bytes=0;return;}
        if((bytes==14||bytes==16)&&bytes==(answer[5]?14u:16u)&&answer[1]==126&&
           answer[2]<127&&answer[3]==6&&answer[4]==2)received=true;
        else bytes=0;
    }else if(b>=128||bytes>=sizeof answer)bytes=0;
    else answer[bytes++]=b;
}
static void gm_poll(void){
    if(searching && (int32_t)(now_ms()-expires)>2000){searching=false;report("SCAN EXPIRED / S RETRY");}
    if(!session)return;
    if(test_step && (int32_t)(now_ms()-test_due)>=0){
        tone(false);
        if(test_step==3){test_step=0;report("TEST SENT ON CH 01 02 10");}
        else {test_step++;tone(true);test_due=now_ms()+500;}
    }
    for(int i=0;i<64&&uart_is_readable(uart1);i++){
        unsigned raw=din_read();
        rx_count++;
        if(raw&0xf00){errors++;bytes=0;continue;}
        U b=raw;
        if((b&240)==144)notes++;
        if(searching)gm_input(b);
    }
}
// VGA uses a cached page. Drawing SIO rows must never rescan a directory.
enum { PAGE_ROWS=14 };
static unsigned folders,page_start,return_to;
static bool child,limited,list_error,building,playlist,aborted;
static unsigned remaining;
static void queue_cancel(void){
    if(building){U data[40];mp_random_reply(2,data);}
    building=false;
}
static bool list_dirty;
static char page_names[PAGE_ROWS][33],location[33];
static void show_page(void){
    list_dirty=true;
    page_start=track?1+((track-1)/PAGE_ROWS)*PAGE_ROWS:1;
    memset(page_names,0,sizeof page_names);
    for(unsigned i=0;i<PAGE_ROWS&&page_start+i<=tracks;i++){
        unsigned n=page_start+i;
        U r[40];
        mp_browser_reply(n<=folders?3:2,n<=folders?n:n-folders,r);
        if(!r[4])memcpy(page_names[i],r+8,32);
    }
    strcpy(song,track?page_names[track-page_start]:"");
}
static void open_list(unsigned folder,unsigned select){
    playlist=false;queue_cancel();
    U r[40],d[40];
    mp_browser_reply(folder?4:1,folder,r);
    bool failed=r[4]!=0;
    if(folder&&failed)mp_browser_reply(1,0,r);
    mp_browser_reply(3,0,d);
    child=(r[7]&2)!=0;
    limited=((r[7]|d[7])&1)!=0;
    list_error=r[4]||d[4];
    folders=list_error?0:d[5];
    tracks=list_error?0:folders+r[5];
    track=!tracks?0:select&&select<=tracks?select:1;
    memcpy(location,r+8,32);location[32]=0;
    show_page();
    if(failed)report("CANNOT OPEN FOLDER / L ROOT");
}
static void move_list(int step){
    if(!tracks)return;
    int n=(int)track+step;
    if(n<1)n=step==-1?(int)tracks:1;
    if(n>(int)tracks)n=step==1?1:(int)tracks;
    track=(unsigned)n;
    list_dirty=true;
    if(track<page_start||track>=page_start+PAGE_ROWS)show_page();
    else strcpy(song,page_names[track-page_start]);
    report("");
}
static bool files_visible;
static uint32_t started_ms;
static unsigned levels[16];
static const char *instrument(unsigned i){
    static const char *const names[]={
      "Grand piano","Bright piano","Electric grand","Honky-tonk","E. piano 1","E. piano 2","Harpsichord","Clavinet",
      "Celesta","Glockenspiel","Music box","Vibraphone","Marimba","Xylophone","Tubular bells","Dulcimer",
      "Drawbar organ","Perc. organ","Rock organ","Church organ","Reed organ","Accordion","Harmonica","Tango accordion",
      "Nylon guitar","Steel guitar","Jazz guitar","Clean guitar","Muted guitar","Overdrive guitar","Distorted guitar","Guitar harmonics",
      "Acoustic bass","Finger bass","Pick bass","Fretless bass","Slap bass 1","Slap bass 2","Synth bass 1","Synth bass 2",
      "Violin","Viola","Cello","Contrabass","Tremolo strings","Pizzicato","Harp","Timpani",
      "Strings 1","Strings 2","Synth strings 1","Synth strings 2","Choir aahs","Voice oohs","Synth voice","Orchestra hit",
      "Trumpet","Trombone","Tuba","Muted trumpet","French horn","Brass section","Synth brass 1","Synth brass 2",
      "Soprano sax","Alto sax","Tenor sax","Baritone sax","Oboe","English horn","Bassoon","Clarinet",
      "Piccolo","Flute","Recorder","Pan flute","Blown bottle","Shakuhachi","Whistle","Ocarina",
      "Square lead","Saw lead","Calliope","Chiff lead","Charang","Voice lead","Fifths lead","Bass + lead",
      "New age pad","Warm pad","Polysynth pad","Choir pad","Bowed pad","Metallic pad","Halo pad","Sweep pad",
      "Rain","Soundtrack","Crystal","Atmosphere","Brightness","Goblins","Echoes","Sci-fi",
      "Sitar","Banjo","Shamisen","Koto","Kalimba","Bagpipe","Fiddle","Shanai",
      "Tinkle bell","Agogo","Steel drums","Woodblock","Taiko","Melodic tom","Synth drum","Reverse cymbal",
      "Fret noise","Breath noise","Seashore","Bird tweet","Telephone","Helicopter","Applause","Gunshot"
    };
    _Static_assert(sizeof names/sizeof *names==128,"GM programs");
    if(rack&&target[i]==EMT){
        static const char *const emt[]={"Piano 1","Piano 2","E.Piano 1","E.Piano 2","Harpsichord","Guitar","Strings","Brass","Choir","Upright bass","Electric bass","Slap bass"};
        unsigned p=patch[i];return p<12?emt[p]:"EMT-10";
    }
    if(rack&&target[i]==FB)return "FM voice";
    if(rack&&target[i]==RD)return "RD-6 drums";
    if(gaia&&(!rack||target[i]==BASE||target[i]==GAIA)&&dest[i]==synth&&synth)return "GAIA synth";
    if(dest[i]==10)return "Drum kit";
    return names[patch[i]&127];
}
static void queue_tick(bool begin){
    U data[40];mp_random_reply(begin?3:1,data);
    building=data[4]==6;
    if(building){report("SHUFFLING / X CANCEL");return;}
    if(data[4]||!data[5]){report("NO PLAYLIST / L ROOT");return;}
    playlist=true;child=limited=list_error=false;
    folders=0;tracks=data[5];track=1;strcpy(location,"/MIDI / SHUFFLE");
    show_page();report("RETURN PLAY QUEUE / X STOP");
}
static void gm_start(void){
    awaiting=false;
    if(!mp_start()){report("LOAD FAILED / CHECK MIDI FILE");return;}
    for(int i=0;i<16;i++){peak[i]=levels[i]=0;patch[i]=0;}
    files_visible=false;started_ms=now_ms();bypass=false;gm_stream=true;playing=1;report("PLAYING / X STOP");
}
void gm_control(int c,int busy){
    if(rd_open){
        rd_key(c);
        if(c!=27&&c!='?'&&c!=1)return;
    }
    // A view change consumes the key, but still service pending loads and
    // end-of-song transitions just as we would on an idle poll.
    if(c==127||c=='V'){files_visible=!files_visible;c=0;}
    if(busy){
        if(c=='X'||c==27){aborted=true;mp_stop();report("STOPPING");}
        return;
    }
    bool advance=false;
    if(gm_stream){
        gm_stream=false;playing=0;
        if(rack&&!c&&!aborted){
            if(mp_state()==MP_ERROR)advance=skip_bad&&remaining;
            else if(playlist&&track<tracks)advance=true;
            else if(repeat){if(playlist)move_list(1);c='P';}
        }
        report(mp_state()==MP_ERROR?"PLAYBACK ERROR":"STOPPED / B NEXT OR P PLAY");
    }
    if(c==27)gm_end();
    if(c==27||c=='X'){
        queue_cancel();cancel_test();
        if(awaiting)mp_stop();
        awaiting=searching=false;report("STOPPED");
        return;
    }
    if(building){queue_tick(false);return;}
    if(c=='A'&&!test_step&&!awaiting&&!searching)c=rack?'?':1;
    if(test_step && c!='?'&&c!=1)return;
    if(c=='?'||c==1)cancel_test();
    if(awaiting){
        if(mp_state()==MP_LOADING)return;
        gm_start();
        if(playing||!rack||!skip_bad||!remaining)return;
        advance=true;
    }
    if(!session||c=='?'||c==1){
        rack=c==1;model_len=0;device=NULL;memset(target,0,16);
        rd_load();stop();files_visible=false;session=true;return_to=1;open_list(0,1);gm_scan();return;
    }
    if(c=='T'){
        searching=false;test_step=1;tone(true);test_due=now_ms()+500;
        report("DIRECT TEST / CH 01 02 10");return;
    }
    if(c=='0'&&!searching&&!awaiting&&!building&&!rack){
        rd_open=true;rd_confirm=false;report("P PLAY / T TEST / W SAVE");return;
    }
    if(c=='S'){gm_scan();return;}
    if(c=='C'){choose(sc55_key,5,NULL);return;}
    if(c=='G'){choose(gaia_key,5,NULL);return;}
    if(c=='D'){choose(gm_key,5,NULL);return;}
    if(searching&&reading){
        if(received){
            synth=answer[11+17]+1;
            report("GAIA CHANNEL READ / W SAVE");
        }else if((int32_t)(now_ms()-expires)>=0)report("NO SYSTEM REPLY / H SET RX/TX");
        else return;
        searching=reading=false;return;
    }
    if(searching){
        if(received)choose(answer+5,bytes-9,answer);
        else if((int32_t)(now_ms()-expires)>=0){
            choose(gm_key,5,NULL);
            if(echo)report("REQUEST ECHO / CHECK LOOP OR THRU");
        }
        else return;
    }
    if(!model_len){choose(gm_key,5,NULL);return;}
    if(advance){remaining--;move_list(1);c='P';}
    // Keep actions that can change or save a profile on the visible player.
    if(files_visible&&c&&c<128&&strchr("JKMOINZWHYURE",c)){
        report("TAB TO PLAYER FOR ROUTING");return;
    }
    if(rack&&c=='Q'){files_visible=true;queue_tick(true);return;}
    if(rack&&c=='L'&&!files_visible){repeat=!repeat;report(repeat?"LOOP ON / W SAVE":"LOOP OFF / W SAVE");return;}
    if(rack&&c=='E'){skip_bad=!skip_bad;report(skip_bad?"SKIP ERRORS ON / W SAVE":"SKIP ERRORS OFF / W SAVE");return;}
    if((c>=28&&c<=31)||(c>0&&c<128&&strchr("BF-=+*<>",c))||c==126||c==8||c=='L')
        files_visible=true;
    switch(c){
    case ' ':
        if(track>folders){files_visible=false;report("EDIT ROUTES / P PLAY / W SAVE PROFILE");}
        else report("SELECT A MIDI FILE FIRST");
        break;
    case 'B':case '=':case 29:move_list(1);break;
    case 'F':case '-':case 28:move_list(-1);break;
    case '*':case '>':case 31:move_list(PAGE_ROWS);break;
    case '+':case '<':case 30:move_list(-PAGE_ROWS);break;
    case 126:case 8:case 'L':report("ROOT / RETURN OPEN OR PLAY");open_list(0,child?return_to:1);break;
    case 155:case 13:case 'P':
        if(!track){files_visible=true;report("EMPTY / L ROOT");break;}
        if(track<=folders){files_visible=true;return_to=track;report("BACKSPACE UP / RETURN PLAY");open_list(track,1);break;}
        aborted=false;
        if(!advance)remaining=tracks-track;
        if(!mp_browser_select(track-folders)){report("L REFRESH FILES");break;}
        mp_load();
        if(rack&&skip_bad&&remaining&&mp_state()==MP_ERROR){
            awaiting=true;report("BAD FILE / SKIPPING");return;
        }
        if(mp_state()==MP_LOADING){awaiting=true;report("LOADING / X CANCEL");}
        else gm_start();
        break;
    case 'N':
        if(rack){
            assign(cursor,(target[cursor]+1)%TARGETS);
            report(collision()?"SHARED OUTPUT / O CHANGE CHANNEL":"MODULE CHANGED / W SAVE");
        }break;
    case 'Z':if(rack)split();break;
    case 'J':cursor=(cursor+15)%16;break;
    case 'K':cursor=(cursor+1)%16;break;
    case 'M':muted^=1u<<cursor;report("MUTE CHANGED / W SAVE");break;
    case 'O':dest[cursor]=dest[cursor]%16+1;report("OUTPUT CHANGED / W SAVE");break;
    case 'I':dest[cursor]=cursor+1;report("ORIGINAL CHANNEL / W SAVE");break;
    case 'H':if(gaia){synth=synth%16+1;report("MATCH GAIA RX/TX CHANNEL / W SAVE");}break;
    case 'U':
        unit=sc55?(unit+1)%32:gaia?(unit&15)==15?16:unit+1:(unit+1)%127;
        automatic=false;extras=0;
        {char path[56];snprintf(path,sizeof path,"%s.CFG",root);
         int slot=load_path(path,model,model_len,unit);device=slot>=0?profile_at(slot):NULL;}
        report("MANUAL ID / W SAVE");break;
    case 'W':report((rack?rack_save():save_setup())?"SETTINGS SAVED AND VERIFIED":"SAVE FAILED / CHECK SD");break;
    case 'R':
        if(!gaia||unit<16||unit>31){report("SELECT GAIA / CHECK DEVICE ID");break;}
        while(uart_is_readable(uart1))(void)uart_getc(uart1);
        bytes=0;received=false;reading=searching=true;expires=now_ms()+1500;
        send((U[]){240,65,unit,0,0,65,17,1,0,0,0,0,0,0,110,17,247},17);
        report("READING GAIA SYSTEM");break;
    case 'Y':
        if(device&&device->count){
            const Packet *f=&device->actions[0].frames[0];send(f->b,f->n);report("PROFILE SYSEX SENT");
        }else report("NO SYSEX DEFINED");
        break;
    }
}
static void main_row(unsigned row){
    char linebuf[81]={0};
    const char *name=device?device->name:"GENERAL MIDI";
    const char *state=building?"MIX":test_step?"TEST":searching?"SCAN":awaiting?"LOAD":playing?"PLAY":"IDLE";
    unsigned col=7;
    if(row==0){
        char stats[81];
        snprintf(stats,sizeof stats,"  DIN     TX %u  RX %u  9x %u  ERR %u  %s",
                 tx_count,rx_count,notes,errors,echo?"ECHO":"");
        gm_line(6,3,stats);
        if(rack){
            snprintf(stats,sizeof stats,"  Q Shuffle    L Loop (main)   %-3s    E Skip errors %-3s   %s",
                     repeat?"ON":"OFF",skip_bad?"ON":"OFF",collision()?"SHARED CHANNEL":"");
            gm_line(24,3,stats);
        }else gm_line(24,7,"");
        gm_line(7,2,rack?"      IN    OUT   MODULE    PC    INSTRUMENT         VELOCITY            LIVE":
                           "      IN    OUT   PART      GM    INSTRUMENT         VELOCITY            LIVE");
        gm_line(1,6,rack?"  VGAMULTI    Shared DIN 1     N Module    Z Split    A Solo":
                         "  VGAGM       Single profile   A Multi    0 RD-6");
    }
    if(row<16){
        unsigned d=dest[row],v=levels[row],p=patch[row];
        bool drum_route=!rack&&rd.map&&row==9;
        if(drum_route)d=rd.channel;
        bool off=muted&(1u<<row);
        const char *part=drum_route?"RD-6":rack?module_name[target[row]]:off?"MUTED":gaia&&d==synth?"SYNTH":d==10?"DRUMS":"PCM";
        col=row==cursor?3:off?4:d==10?6:7;
        // VGA line() subtracts 32, so 0xA0 renders as an inverse space (solid block).
        static const char bar[] = "\xA0\xA0\xA0\xA0\xA0\xA0\xA0\xA0\xA0\xA0\xA0\xA0\xA0\xA0\xA0\xA0";
        snprintf(linebuf,81,"  %c   %02u    %02u    %-7s   %03u   %-17.17s  %-16.*s    %s",
            row==cursor?'>':' ',row+1,d,part,p+1,drum_route?"RD-6 drums":instrument(row),(int)((v+7)/8),bar,off?"OFF":"ON");
        gm_line(row+8,col,linebuf);
    }else{
        unsigned y=0;
        switch(row){
        case 16:y=2;snprintf(linebuf,81,"  %-20.20s   %s   ID $%02X    %-20s  %s",name,automatic?"AUTO":"USER",unit,identity,state);
            break;
        case 17:y=3;
            if(sc55)snprintf(linebuf,81,"  %.43s   Panel ID %02u   Wire $%02X",device?device->voices:"GS",unit+1,unit);
            else snprintf(linebuf,81,"  %.50s   RX/TX %02u  REV %02X%02X%02X%02X",device?device->voices:"GM",synth,revision[0],revision[1],revision[2],revision[3]);
            break;
        case 18:y=5;snprintf(linebuf,81,"  SELECTED   %03u / %03u    %-32.32s    %s",track,tracks,song,state);
            break;
        case 19:y=25;snprintf(linebuf,81,"  %-40s   W SAVE   U ID   %s",message,sc55?"":"H SYNTH   R READ");
            break;
        case 20:y=26;strcpy(linebuf,"  DEVICE      S Scan     G GAIA   C SC-55   D General MIDI     T Test notes");
            break;
        case 21:y=27;strcpy(linebuf,"  CHANNEL     J/K Select     O Route     I Original     M Mute     W Save");
            break;
        case 22:y=28;snprintf(linebuf,81,"  Y SysEx     %.62s",device?device->sysex:"");
            break;
        case 23:y=4;if(rack&&target[cursor]&&module[target[cursor]])snprintf(linebuf,81,"  %.75s",module[target[cursor]]->controls);else snprintf(linebuf,81,"  %.75s",device?device->controls:"");
            break;
        }
        gm_line(y,row==19?3:row==16||row==18?6:7,linebuf);
    }
}

// All names come from show_page(). Neither Tab nor a meter refresh calls FatFs.
static void files_listing(void){
    char s[81];
    gm_file_line(0,6,"  picoMIDI   /   MIDI FILES                                     TAB   Player");
    snprintf(s,sizeof s,"  %s%.32s",child?"/MIDI/":"",location);
    gm_file_line(2,7,s);
    snprintf(s,sizeof s,"  %u folders    %u tracks    Item %u/%u    Page %u/%u%s",
        folders%100, (tracks-folders)%1000,track%1000,tracks%1000,
        tracks?(page_start-1)/PAGE_ROWS+1:0,(tracks+PAGE_ROWS-1)/PAGE_ROWS,limited?"  MAX":"");
    gm_file_line(3,2,s);
    gm_file_line(5,6,"       NO.    TYPE     NAME");
    for(unsigned i=0;i<PAGE_ROWS;i++){
        unsigned n=page_start+i;
        bool focus=n==track&&track;
        s[0]=0;
        if(!tracks&&!i)strcpy(s,list_error?"  Cannot read /MIDI. L to retry":"  No MIDI files here. L for /MIDI");
        else if(n<=tracks)snprintf(s,sizeof s,"  %c    %03u    %-6s   %.32s",
            focus?'>':' ',n,n<=folders?"[DIR]":"MIDI",page_names[i]);
        gm_file_line(6+i,focus?3:n<=folders?6:7,s);
    }
}
static void files_page(void){
    if(list_dirty){files_listing();list_dirty=false;}
    gm_file_line(21,3,message);
    gm_file_line(23,7,playing?"  Playing   X Stop before choosing another file":
        "  RETURN Open or play    SPACE Select for routing without starting playback");
    gm_file_line(24,7,"  Up/Down (-/=) Move    Left/Right (+/*) Page     BACKSPACE Parent    L Root");
    gm_file_line(26,6,"  TAB or V Player       X Stop       ESC Exit");
    gm_file_line(28,7,"  W saves profile settings. Original MIDI files stay unchanged.");
}

static void refresh_views(void){
    // Only the MIDI producer writes new peaks. Decay once per elapsed
    // interval, independent of page changes or how often SIO polls.
    static uint32_t decay_ms;
    unsigned now=now_ms();
    bool decay=now-decay_ms>=40;
    if(decay)decay_ms=now;
    for(unsigned i=0;i<16;i++){
        U v=peak[i];
        levels[i]=v;
        if(decay&&v)atomic_compare_exchange_strong(&peak[i],&v,v>16?v-16:0);
    }
    if(!gm_begin())return;
    gm_line(0,6,rd_open?"  picoMIDI   /   RD-6                                           0   Back":
                       "  picoMIDI   /   VGAGM                                          TAB   Files");
    if(rd_open){
        for(unsigned i=0;i<24;i++)rd_row(i);
        gm_line(29,7,"");
    }else{
        for(unsigned i=0;i<24;i++)main_row(i);
        unsigned sec=playing?(now-started_ms)/1000:0;
        char footer[81];
        snprintf(footer,sizeof footer,"  %02u:%02u     TAB Files    P Play    X Stop    ESC Exit",sec/60%100,sec%60);
        gm_line(29,6,footer);
        files_page();
    }
    gm_present(files_visible&&!rd_open);
}

// One 40-byte reply supplies all 16 bar heights. ESC retains its binary
// acknowledgement in dispatch.inc. Spare bytes are zero for future use.
void gm_vu(U *out){
    refresh_views();
    memset(out,0,40);
    out[0]='V';out[1]='U';
    for(unsigned i=0;i<16;i++)out[2+i]=(levels[i]*22+126)/127;
}

// Legacy C0..D7 clients continue to receive meter rows only.
void gm_row(unsigned row,U *out){
    refresh_views();
    memset(out,32,40);
    if(row<4||row>=20)return;
    unsigned ch=row-4;
    out[1]='0'+(ch+1)/10;out[2]='0'+(ch+1)%10;
    memset(out+5,128,(levels[ch]*34+126)/127);
}

#include "../sdk/pd.h"
#include "config.inc"
