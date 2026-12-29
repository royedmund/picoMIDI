// Transport commands shared by BASIC, ca65 and the mouse toolbar.
#pragma once
enum { NEW_SONG='N', FILES=9, SAVE_COPY='W', UNDO='U', PLAY=' ', RECORD='R',
       STOP='X', TOGGLE='E', MUTE='M', LOOP='L', CHANNEL='C', PROGRAM='P' };
// Studio owns the DIN queue on core 1. Never enqueue a partial message.
static inline bool enqueue(uint8_t buf[512],int *head,int tail,int status,int a,int b){
    int n=1+length_of(status);
    if(((tail-*head-1)&511)<n)return false;
    uint8_t data[3]={status,a,b};
    for(int i=0;i<n;i++){buf[*head]=data[i];*head=(*head+1)&511;}
    return true;
}
