// MIDITrack owns the existing Studio banks and UART only during PD_TRACK.
// Keep file track and wire channel independent. -1 preserves mixed channels.
#define MT_END 0x0fffffffu
static bool tracking(void){return s->service==PD_TRACK;}
static void mt_reset(bool loaded){
    Song *a=song();
    if(!loaded)a->ppq=24;
    setup_view();
    s->track=(TrackSettings){.solo=-1,.bpm=120,.grid=4,.source=-1,.right=4u*a->ppq};
    for(int j=0;j<16;j++)s->track.channel[j]=-2;
    for(int i=0;i<a->n;i++){
        Event *e=a->e+i;
        if(loaded&&!a->raw[9]&&e->st<240)e->tr=e->st&15;
        if(e->st<240){
            int *c=s->track.channel+e->tr;
            if(*c==-2)*c=e->st&15;
            else if(*c!=(e->st&15))*c=-1;
        }
    }
    for(int j=0;j<16;j++)if(s->track.channel[j]==-2)s->track.channel[j]=j;
    s->pitch=60;s->loop=false;s->tempo=500000;
    memset(s->bars,0,sizeof s->bars);
    memset(s->presets,0,sizeof s->presets);
}
static int mt_encode(Song *a,uint8_t *out){
    return encode_tracks(a,out,16,s->track.override?s->track.bpm:0);
}
static void mt_byte(int b){
    if(((s->head+1)&511)==s->tail){
        s->playing=s->record=false;s->pending=1;message("DIN overload - stopped");return;
    }
    s->fifo[s->head]=b;s->head=(s->head+1)&511;
}
static void mt_release(void){
    for(int p=0;p<128&&s->voices;p++){
        while(s->held[p]){
            int c=s->track.channel[s->sel];
            insert_event(song(),(Event){s->play,128+(c<0?s->sel:c),p,0,s->sel});
            s->held[p]--;s->voices--;
        }
    }
    if(s->play>song()->end&&s->record&&!s->track.waiting)song()->end=s->play;
}
static void mt_stop(void){
    if(s->track.sync==1&&(s->record||s->playing||s->voices))mt_byte(252);
    mt_release();s->track.waiting=false;s->record=false;
}
static void mt_silence(void){
    s->monitoring=false;
    for(int c=0;c<16;c++){emit(176+c,64,0);emit(176+c,123,0);}
}
static void mt_seek(uint32_t pos){
    Song *a=song();s->idx=0;s->play=pos;
    s->tempo=60000000/s->track.bpm;
    while(s->idx<a->n&&a->e[s->idx].t<pos){
        Event e=a->e[s->idx++];
        if(!s->track.override&&sequence_tempo(a,e))event_out(e);
    }
}
static void mt_due(void){
    Song *a=song();
    while(s->idx<a->n&&a->e[s->idx].t<=s->play&&!s->pending){
        Event e=a->e[s->idx++];
        if(e.st==255){if(!s->track.override)event_out(e);continue;}
        if(e.st>=240||(s->mute&(1<<e.tr))||(s->track.solo>=0&&s->track.solo!=e.tr))continue;
        emit(e.st,e.a,e.b);
        if(note(e))s->bars[e.tr]=(e.b+15)/16;
    }
}
static void mt_start(bool rec){
    TrackSettings *m=&s->track;
    if(rec)checkpoint();
    s->limit=song()->end;
    if(song()->n&&song()->e[song()->n-1].t>s->limit)s->limit=song()->e[song()->n-1].t;
    if(!rec&&!s->limit&&!s->loop){message("Empty song");return;}
    mt_silence();
    s->record=rec;s->playing=!rec;
    s->last=time_us_64();s->remain=s->tickPhase=0;
    mt_seek(s->loop?m->left:s->cursor);
    m->waiting=m->sync==2;
    if(m->sync==1){
        unsigned spp=(uint64_t)s->play*4/song()->ppq;
        if(spp>16383){stop();message("Position exceeds MIDI SPP");return;}
        if(spp){mt_byte(242);mt_byte(spp&127);mt_byte(spp>>7);}
        mt_byte(spp?251:250);
    }
    if(!m->waiting)mt_due();
    if(s->pending)return;
    message(m->waiting?"Waiting for MIDI Start / Continue":rec?"Recording DIN / X stop":"Playing / X stop");
}
static void mt_advance(void){
    TrackSettings *m=&s->track;
    if(s->play>=MT_END){stop();message("Timeline full");return;}
    s->play++;
    if(s->record&&m->punch&&s->play>=m->right){stop();message("Punch complete");return;}
    if(s->loop&&s->play>=m->right){
        mt_release();mt_silence();mt_seek(m->left);
    }
    mt_due();
    if(s->playing&&!s->loop&&s->play>=s->limit){stop();message("End");}
}
static void mt_input(Event e){
    TrackSettings *m=&s->track;
    if(e.st>=240){
        if(m->sync!=2)return;
        if(e.st==252){stop();message("External stop");return;}
        if(e.st==242){
            uint64_t t=(e.a+128*e.b)*(uint64_t)song()->ppq/4;
            if(t<=MT_END&&!s->record){s->cursor=t;mt_silence();mt_seek(t);s->tickPhase=0;}
        }
        if(!s->record&&!s->playing)return;
        if(e.st==250||e.st==251){
            if(e.st==250){mt_release();mt_silence();mt_seek(0);s->tickPhase=0;}
            m->waiting=false;mt_due();message("External clock");
        }
        if(e.st==248&&!m->waiting){
            s->tickPhase+=song()->ppq;
            while(s->tickPhase>=24&&(s->playing||s->record)){s->tickPhase-=24;mt_advance();}
        }
        return;
    }
    if(s->browser||s->playing||m->waiting||e.st<128)return;
    if(m->filter&&!note(e)&&!off(e))return;
    if(!s->record&&note(e)){s->dirty=true;s->monitoring=true;}
    int c=m->channel[s->sel];e.st=(e.st&240)|(c<0?s->sel:c);
    e.tr=s->sel;e.t=s->play;
    if(s->record&&(!m->punch||s->play>=m->left)){
        if(off(e)&&!s->held[e.a]){emit(e.st,e.a,e.b);return;}
        if(!off(e)&&(song()->n+s->voices+1+note(e)>MAX_EVENTS||s->held[e.a]==255)){
            stop();message("Full - take closed");return;
        }
        if(note(e)){s->held[e.a]++;s->voices++;}
        if(off(e)){s->held[e.a]--;s->voices--;}
        // All events due at this tick have been played, including overdubs.
        insert_event(song(),e);s->idx++;
        s->dirty=true;
    }
    emit(e.st,e.a,e.b);
    if(note(e))s->bars[e.tr]=(e.b+15)/16;
}
static void mt_tick(uint64_t now){
    if(s->track.sync!=2&&(s->playing||s->record)){
        s->remain+=(now-s->last)*song()->ppq;s->last=now;
        while((s->playing||s->record)&&s->remain>=(unsigned)s->tempo){
            s->remain-=s->tempo;
            if(s->track.sync==1){
                s->tickPhase+=24;
                while(s->tickPhase>=(unsigned)song()->ppq){
                    s->tickPhase-=song()->ppq;mt_byte(248);
                }
            }
            mt_advance();
        }
    }
    if(uart_is_readable(uart1)){
        uint8_t data[64];uint16_t n=0;din_receive(data,&n);
        for(int i=0;i<n&&!s->pending;i+=4)
            if(data[i]==3||data[i]>=8)mt_input((Event){0,data[i+1],data[i+2],data[i+3],0});
    }
}
