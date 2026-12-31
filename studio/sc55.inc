// MIDILIVE Sound Canvas performance mode. Reuse the Axiom map storage
// exclusively while PD_LIVE is active. The six transport slots stay unused.
static const int sc_cc[8]={7,10,1,11,91,93,7,91};
static const char *const sc_names[]={"Volume","Pan","Mod","Express","Reverb","Chorus","Kit vol","Kit verb"};
static const int sc_notes[8]={36,38,39,42,45,48,46,49};
static const char *const sc_kit[]={"Kick","Snare","Clap","Closed hat","Low tom","High tom","Open hat","Crash"};
static void sc_set(int i,int value){
    s->slider=i;s->controls[i]=clamp(value,0,127);
    emit(i<6?0xb0:0xb9,sc_cc[i],s->controls[i]);s->dirty=true;
}
static void sc_start(void){
    if(s->playing||s->record||s->changed||s->browser||s->pending){
        message("Stop and save changes before SC-55");return;
    }
    stop();uiModal(&s->g);s->row=s->ch=s->mute=0;
    memset(&s->fb,0,sizeof s->fb);
    fb_init();s->fb.lcd=false;s->sc=true;
    s->fb.loaded=sd_call(SD_FB_READ,0);
    s->sc_custom=s->fb.loaded;
    const int defaults[]={96,64,0,127,40,0,96,32};
    for(int i=0;i<8;i++)sc_set(i,defaults[i]);
    s->slider=0;s->program[0]=0;emit(0xc0,0,0);
    message(s->fb.loaded?"Axiom map loaded":"Default map / T to learn");
}
static void sc_hit(int i){
    s->fb.pad=14+i;s->dirty=true;
}
static void sc_action(int k){
    if(k=='X'||k=='T'){
        stop();uiModal(&s->g);s->fb.pad=0;
        s->fb.learn=k=='T'&&!s->fb.learn?1:0;
        message(s->fb.learn?"Turn B1 first / T cancels":"Ready");return;
    }
    if(s->fb.learn)return;
    if(k>='1'&&k<='8'){s->slider=k-'1';return;}
    if(k=='<'||k=='>')sc_set(s->slider,s->controls[s->slider]+(k=='>'?1:-1));
    if(k=='O'||k=='P'){
        s->program[0]=(s->program[0]+(k=='P'?1:127))%128;
        emit(0xc0,s->program[0],0);
    }
    // Short audition hits use the same drum mapping as the physical pads.
    const char *keys="ASDFGHJK";
    for(int i=0;i<8;i++)if(k==keys[i]){
        sc_hit(i);emit(0x99,sc_notes[i],96);emit(0x89,sc_notes[i],0);
    }
}
static void sc_input(Event e){
    int type=e.st>>4,ch=e.st&15,id=ch*128+e.a;
    if(type<8||type>14||e.a>127||e.b>127)return;
    if(s->fb.learn){
        int j=s->fb.learn-1;
        if(j<8){
            if(type!=11||e.a>=120||e.a==64)return;
        }else if(!note(e)){
            if(type!=11||!e.b||e.a>=120||e.a==64)return;
            id|=4096;
        }
        for(int i=j<8?0:14;i<j;i++)if(s->fb.candidate[i]==id)return;
        if(id&4096)for(int i=0;i<8;i++)if(s->fb.candidate[i]==(id&2047))return;
        s->fb.candidate[j]=id;s->dirty=true;
        if(j==7)s->fb.learn=15;
        else if(j==21){
            for(int i=0;i<8;i++){
                s->fb.map[i]=s->fb.candidate[i];
                s->fb.map[14+i]=s->fb.candidate[14+i];
            }
            s->sc_custom=true;s->fb.learn=0;s->fb.save=true;message("Saving Axiom map");
        }else s->fb.learn++;
        return;
    }
    if(type==11)for(int i=0;i<8;i++){
        if(s->fb.map[i]==id||(!s->sc_custom&&e.a==16+i)){
            sc_set(i,e.b);return;
        }
    }
    if(type==8||type==9||type==10||type==11){
        for(int i=0;i<8;i++)if(s->fb.map[14+i]==(type==11?id|4096:id)){
            if(type==11)type=e.b?9:8;
            if(type==9&&e.b)sc_hit(i);
            emit((type<<4)|9,sc_notes[i],e.b);return;
        }
    }
    if(ch==9)return;
    // Collapse one keyboard zone (including the bench CH3 preset) to part 1.
    if(type==11&&e.a!=1&&e.a!=64&&e.a!=120&&e.a!=123)return;
    if(type==12){s->program[0]=e.a;s->dirty=true;}
    if(type==11&&e.a==1){sc_set(2,e.b);return;}
    emit(type<<4,e.a,e.b);
}
static void sc_panel(uint8_t *p,int r){
    char line[41]={0};
    if(!r)strcpy(line," AXIOM 25  /  SOUND CANVAS");
    if(r==2)snprintf(line,sizeof line," CH 01  Keys   Program %03d",1+s->program[0]);
    if(r==4)strcpy(line," 01     Keyboard");
    if(r==13)strcpy(line," 10     Percussion");
    if(r==20)snprintf(line,sizeof line," %.38s",s->msg);
    if(r==21)strcpy(line," 1-8 select   < > adjust   O P voice");
    if(r==22)strcpy(line," ASDFGHJK pads   T learn   X panic");
    if(r==23)strcpy(line," ESC exit");
    pd_init(p,PD_LIVE,r,PD_ACTIVITY);pd_text(p,line,!r);
    for(int i=0;i<16;i++){p[PD_BARS+i]=s->bars[i];if(s->bars[i])s->bars[i]--;}
}
