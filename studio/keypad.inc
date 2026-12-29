// While the Atari foreground is inside pad_read there are no app requests.
// Reuse only the synchronous Axiom codec scratch. Restore before any other
// command, including a disk access. Studio's wide scanout is exclusive.
#ifndef STUDIO_HOST
extern uiKeypad *pad_memory(void);
extern uint32_t *pad_frame(bool *borrowed);
extern void pad_release(void);
static uiKeypad *pad;
static uint64_t pad_until,pad_last;
static bool borrowed;
static unsigned pad_id,pad_result;
void pad_close(void){
    if(!pad)return;
    uiStopUSB();
    memcpy(pad->g.fb,pad->saved,sizeof pad->saved);
    if(borrowed)pad_release();
    pad=NULL;
}
void pad_idle(void){
    if(!pad)return;
    uint64_t now=time_us_64();
    if(now>=pad_until){pad_close();return;}
    if(now-pad_last<1000)return;
    pad_last=now;uiPollUSB();
    Gui *g=&pad->g;
    uiEvent e;uiAction a;
    if(g->mouse.head==g->mouse.tail)return;
    uiPointer(g,false);
    while(getNextEvent(&g->mouse,&e)){
        if(uiDispatch(g,e,&a)&&e.id==UIEVT_MOUSEBUTTONUP&&!pad_result)
            pad_result=1u+(a.key<=48?scan[a.key-1]:padTools(pad_id)[a.key-49].code);
    }
    uiPointer(g,true);
}
void pad_reply(unsigned id,uint8_t *p){
    pd_init(p,PD_PAD,0,0);
    if(!id||id>APP_COUNT||(pad&&id!=pad_id)){
        pad_close();p[5]=PD_EXIT;return;
    }
    if(!pad){
        uint32_t *frame=pad_frame(&borrowed);
        if(!frame){p[5]=PD_EXIT;return;}
        pad=pad_memory();pad_id=id;pad_result=0;
        memcpy(pad->saved,frame,sizeof pad->saved);
        uiInit(&pad->g,frame,studio_face);
        if(!uiStartUSB(&pad->g.mouse)){pad_close();p[5]=PD_EXIT;return;}
        padPaint(&pad->g,id,studio_face);
    }
    pad_until=time_us_64()+1500000;
    // Repeat a selection until the client closes the panel. A retransmit
    // of the same SIO frame cannot silently consume a click.
    if(pad_result){
        p[5]=PD_EXIT;p[6]=pad_result-1;p[7]=p[6]^255;
    }
}
#endif
