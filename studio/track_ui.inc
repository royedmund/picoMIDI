// Shared ATASCII and mouse controller. All destructive edits use the spare bank.
enum { MT_LIST=900, MT_STEPS };
static int mt_step(void){
    return s->track.grid?clamp(song()->ppq/s->track.grid,1,32767):1;
}
// Compute visible cells once per frame, independently of the scanout strips.
static void mt_overview(void){
    unsigned unit=mt_step();
    unsigned pos=s->playing||s->record?s->play:s->cursor;
    s->pageStart=pos/(16*unit)*(16*unit);
    memset(s->counts,0,sizeof s->counts);
    memset(s->accents,0,sizeof s->accents);
    for(int i=0;i<song()->n;i++){
        Event e=song()->e[i];
        if(!note(e))continue;
        s->counts[e.tr]++;
        if(e.tr!=s->sel||e.t<s->pageStart)continue;
        unsigned cell=(e.t-s->pageStart)/unit;
        if(cell>=16)continue;
        if(!s->accents[cell]||e.a==s->pitch){
            s->steps[cell]=e.a;s->accents[cell]=e.b;
        }
    }
}
static void mt_quantize(void){
    Song *a=song();unsigned grid=mt_step();
    checkpoint();
    for(int i=0;i<a->n;i++){
        Event *e=a->e+i;
        if(e->tr!=s->sel||!note(*e))continue;
        int j=partner(a,i);
        if(j<0)continue;
        unsigned start=(e->t+grid/2)/grid*grid;
        unsigned end=start+(a->e[j].t-e->t);
        if(end>MT_END)continue;
        e->t=start;a->e[j].t=end;
        if(end>a->end)a->end=end;
    }
    // Stable order preserves simultaneous controller and note messages.
    for(int i=1;i<a->n;i++){
        Event e=a->e[i];int j=i;
        while(j&&a->e[j-1].t>e.t){a->e[j]=a->e[j-1];j--;}
        a->e[j]=e;
    }
    message("Quantised / U undo");
}
// Session labels only. No device-specific messages or automatic channel changes.
static const char *mt_devices[]={"MIDI","SH-01","SC-55","EMT-10","RD-6"};
static void mt_key(int k,int previous){
    Song *a=song();TrackSettings *m=&s->track;
    unsigned step=mt_step();
    int j=s->sel,c=m->channel[j];
    if(k=='M'||k=='S'){
        if(k=='M')s->mute^=1<<j;
        else m->solo=m->solo==j?-1:j;
        mt_silence();return;
    }
    if(k>='1'&&k<='3'){
        int i=k-'1';
        if(previous==k){s->presets[i]=s->mute;message("Mute preset stored");}
        else {s->confirm=k;message("Repeat to store / 4-6 recall");}
        return;
    }
    if(k>='4'&&k<='6'){s->mute=s->presets[k-'4'];mt_silence();return;}
    if(s->playing||s->record){message("X stops transport before editing");return;}
    if((k=='-'||k=='='||k=='C'||k=='N')&&s->monitoring)mt_silence();
    if(k=='-'){s->sel=clamp(j-1,0,15);return;}
    if(k=='='){s->sel=clamp(j+1,0,15);return;}
    if(k==PLAY||k=='R'){
        if(k=='R'&&m->punch&&!s->loop&&s->cursor>=m->right){message("Cue before OUT first");return;}
        mt_start(k=='R');return;
    }
    switch(k){
    case '!':
        m->device[j]=(m->device[j]+1)%5;
        message(m->device[j]==4?"RD-6 grid in MIDIBEAT / use CH 10":"Label only / C changes MIDI channel");
        break;
    case 'N':
        if(s->changed&&previous!=k){s->confirm=k;message("N again discards edits");break;}
        a->n=a->end=0;mt_reset(false);strcpy(s->name,"UNTITLED");message("New / 24 PPQ");break;
    case 'W':
        if(m->override&&m->bpm<4){message("MIDI export needs at least 4 BPM");break;}
        s->undo=false;sd_call(SD_COPY,0);message(sd_result);
        if(!strcmp(sd_result,"Saved and verified"))s->changed=false;
        break;
    case 'U':
        if(!s->undo){message("No undo available");break;}
        s->bank^=1;*m=s->prior;mt_seek(0);s->undo=false;s->changed=true;message("Edit undone");break;
    case '0':s->cursor=0;break;
    case '9':case '/':
        for(int i=0;i<a->n;i++){
            Event e=a->e[k=='9'?i:a->n-1-i];
            if(e.tr==j&&note(e)&&(k=='9'?e.t>s->cursor:e.t<s->cursor)){
                s->cursor=e.t;s->pitch=e.a;s->vel=e.b;return;
            }
        }
        message("No more notes on track");break;
    case '+':s->cursor=s->cursor>=step?s->cursor-step:0;break;
    case '*':if(s->cursor<=MT_END-step)s->cursor+=step;break;
    case 'J':s->cursor=s->cursor>=4u*a->ppq?s->cursor-4u*a->ppq:0;break;
    case 'K':if(s->cursor<=MT_END-4u*a->ppq)s->cursor+=4u*a->ppq;break;
    case 'I':if(s->cursor<m->right)m->left=s->cursor;else message("Set OUT after IN");break;
    case 'O':if(s->cursor>m->left)m->right=s->cursor;else message("OUT must follow IN");break;
    case 'P':m->punch=!m->punch;break;
    case 'F':m->filter=!m->filter;break;
    case 'Y':m->sync=(m->sync+1)%3;break;
    case 'G':m->grid=m->grid==8?0:m->grid?m->grid*2:1;break;
    case 'A':case 'Z':s->pitch=clamp(s->pitch+(k=='A'?1:-1),0,127);break;
    case 'V':case 'B':s->vel=clamp(s->vel+(k=='V'?4:-4),1,127);break;
    case '<':case '>':case ',':case '.':
        if(!m->override&&a->n&&previous!=k){s->confirm=k;message("Repeat for fixed tempo / U undo");break;}
        checkpoint();m->override=true;
        m->bpm=clamp(m->bpm+(k=='<'?-1:k=='>'?1:k==','?-10:10),2,750);
        s->tempo=60000000/m->bpm;break;
    case 'C':
        checkpoint();c=m->channel[j]=(c+1)&15;
        for(int i=0;i<a->n;i++)if(a->e[i].tr==j&&a->e[i].st<240)
            a->e[i].st=(a->e[i].st&240)|c;
        message("Channel reassigned");break;
    case 155:case 'E':
        if(a->n>MAX_EVENTS-2||s->cursor>MT_END-step){message("No room for note");break;}
        checkpoint();if(c<0)c=j;
        insert_event(a,(Event){s->cursor,144+c,s->pitch,s->vel,j});
        s->cursor+=step;
        insert_event(a,(Event){s->cursor,128+c,s->pitch,0,j});
        if(s->cursor>a->end)a->end=s->cursor;
        message("Note added / + back for chord");break;
    case 'D':
        for(int i=0;i<a->n;i++){
            Event e=a->e[i];
            if(e.tr==j&&note(e)&&e.a==s->pitch&&e.t>=s->cursor&&e.t<s->cursor+step){
                int b=partner(a,i);checkpoint();
                if(b>=0)remove_event(a,b);
                remove_event(a,i);message("Note deleted");return;
            }
        }
        message("No matching note in step");break;
    case 'Q':mt_quantize();break;
    case 'T':case '7':{
        int delta=k=='T'?1:-1;
        for(int i=0;i<a->n;i++){
            Event e=a->e[i];
            if(e.tr==j&&(note(e)||off(e)||(e.st>>4)==10)&&(unsigned)(e.a+delta)>127){
                message("Transpose outside MIDI range");return;
            }
        }
        checkpoint();
        for(int i=0;i<a->n;i++){
            Event *e=a->e+i;
            if(e->tr==j&&(note(*e)||off(*e)||(e->st>>4)==10))e->a+=delta;
        }
        message("Track transposed");break;}
    case '8':
        if(m->source<0){m->source=j;message("Select destination / merge again");break;}
        if(m->source==j){m->source=-1;message("Merge cancelled");break;}
        checkpoint();
        if(m->channel[m->source]!=c)m->channel[j]=-1;
        for(int i=0;i<a->n;i++)if(a->e[i].tr==m->source&&a->e[i].st<240)a->e[i].tr=j;
        m->source=s->prior.source=-1;message("Merged / U unmerge");break;
    }
}
static const char *mt_mix(int j){
    return (s->mute&(1<<j))?"MUTE":s->track.solo==j?"SOLO":s->track.solo>=0?" -- ":" ON ";
}
static const char *mt_sync(void){
    return s->track.sync==2?"EXT":s->track.sync?"OUT":"INT";
}
static void mt_draw(void){
    Gui *g=&s->g;TrackSettings *m=&s->track;Song *a=song();
    uint32_t pos=s->playing||s->record?s->play:s->cursor;
    g->count=0;box(g,0,0,640,480,0);box(g,0,0,640,26,4);
    text(8,5,7,"MIDITrack III  /  %-12s %s    %s   %4d / 1536     %s",s->name,s->changed?"*":" ",state(),a->n,mt_sync());
    if(s->browser)uiFiles(g,&s->files);
    else{
        static const char *top[]={"New","Files","Save","Undo","Play","Stop","Record","Loop"};
        for(int i=0;i<8;i++)uiButton(g,(Hit){8+79*i,32,74,25,"N\tWU XRL"[i]},top[i],
            (i==7&&s->loop)||(i==4&&s->playing)?2:i==6?3:6);
        text(10,65,6,"TR  CH  MIX    NOTES   ACTIVITY");
        uiPaintBox(g,(Hit){8,86,279,336,MT_LIST});
        for(int j=0;j<16;j++){
            int y=86+j*21;
            if(s->sel==j)box(g,8,y,279,20,4);
            text(12,y+2,7,"%02d  %02d  %s   %4u",j+1,m->channel[j]+1,mt_mix(j),(unsigned)s->counts[j]);
            uiLevelBar(g,(Hit){194,y+5,83,10,0},s->bars[j],8,j==9?3:2);
        }
        text(300,65,7,"T %9u  IN %9u  OUT %9u",pos,m->left,m->right);
        text(302,88,3,"%3d BPM   PPQ %5d    STEP %5d",60000000/s->tempo,a->ppq,mt_step());
        text(302,111,6,"TR %02d  NOTE %03d  VEL %03d",s->sel+1,s->pitch,s->vel);
        char label[16];snprintf(label,sizeof label,"! %s",mt_devices[m->device[s->sel]]);
        uiButton(g,(Hit){524,107,108,25,'!'},label,6);
        static const char *labels[]={
            "Mute M","Solo S","Channel C","Cue 0","Back +","Next *",
            "Bar - J","Bar + K","Grid G","Set IN I","Set OUT O","Punch P",
            "BPM - <","BPM + >","Sync Y","Pitch - Z","Pitch + A","Insert E",
            "Vel - B","Vel + V","Delete D","Down 7","Up T","Quant Q",
            "Filter F","Merge 8","Prev /","-10 BPM ,","+10 BPM .","Find 9"};
        static const char keys[]="MSC0+*JKGIOP<>YZAEBVD7TQF8/,.9";
        for(int i=0;i<30;i++){
            int k=keys[i];
            bool on=(k=='P'&&m->punch)||(k=='F'&&m->filter)||(k=='8'&&m->source>=0)||
                (k=='L'&&s->loop)||(k=='S'&&m->solo==s->sel)||(k=='M'&&(s->mute&(1<<s->sel)));
            uiButton(g,(Hit){300+i%3*112,138+i/3*28,108,25,k},labels[i],on?2:4);
        }
        uiPaintBox(g,(Hit){8,426,624,24,MT_STEPS});
        for(int i=0;i<16;i++){
            int x=8+39*i;
            bool here=pos/(unsigned)mt_step()%16==(unsigned)i;
            box(g,x,426,37,24,here?3:s->accents[i]?6:4);
            if(s->accents[i]){
                text(x+6,429,0,"%03d",s->steps[i]);
                box(g,x,447,37*s->accents[i]/127,3,2);
            }else text(x+6,429,here?0:7,"---");
        }
    }
    text(10,457,3,"%.48s",s->msg);
    text(415,457,7,"H display   ESC exit");
}
static void mt_panel(int r,char *t){
    if(!r)snprintf(t,48," MIDITrack III   %-4s  %s   %3d BPM",state(),mt_sync(),60000000/s->tempo);
    if(r==1)snprintf(t,48," %-12s %s   %4d / 1536 events",s->name,s->changed?"*":" ",song()->n);
    if(r==2)snprintf(t,48," Tick %9u  Pitch %3d  Vel %3d",s->playing||s->record?s->play:s->cursor,s->pitch,s->vel);
    if(r==3)strcpy(t," TR  DEVICE  CH  MIX            LEVEL");
    if(r>=4&&r<20){
        int j=r-4;
        snprintf(t,48,"%c%02d  %-6s  %02d  %s",s->sel==j?'>':' ',j+1,mt_devices[s->track.device[j]],s->track.channel[j]+1,mt_mix(j));
    }
    if(r==20)snprintf(t,48," %.38s",s->msg);
    if(r==21)strcpy(t," - = track   M mute   S solo   C chan");
    if(r==22)strcpy(t," + * step    RETURN add   R record");
    if(r==23)strcpy(t," X stop  W save  TAB files  ESC exit");
}
