// FatFs is already mounted by the firmware. Keep handles in the session,
// not on the small MCU stack. Only handle short names inside 0:/MIDI.
#pragma once
#include "ff.h"
#include "sequence.h"
#include <stdio.h>
#include <strings.h>
typedef struct { FIL f; DIR dir; FILINFO info; char names[16][13]; int page,count,index; } Library;
static inline bool browse(Library *l,int page){
    l->count=l->index=0;if(page<0||page>65535)return false;l->page=page;
    FRESULT r=f_mkdir("0:/MIDI");
    if((r!=FR_OK&&r!=FR_EXIST)||f_opendir(&l->dir,"0:/MIDI")!=FR_OK)return false;
    int skip=page*16;
    while(l->count<16){
        r=f_readdir(&l->dir,&l->info);
        char *p=l->info.fname;
        if(r!=FR_OK||!*p)break;
        if(l->info.fattrib&AM_DIR||strlen(p)>12||strlen(p)<5||strcasecmp(p+strlen(p)-4,".mid"))continue;
        if(skip){skip--;continue;}
        strcpy(l->names[l->count++],p);
    }
    return f_closedir(&l->dir)==FR_OK&&r==FR_OK;
}
static inline bool load_song(Library *l,Song *next){
    if(l->index<0||l->index>=l->count||l->count>16)return false;
    char path[32];snprintf(path,sizeof path,"0:/MIDI/%.12s",l->names[l->index]);
    if(f_open(&l->f,path,FA_READ)!=FR_OK)return false;
    UINT got=0;FSIZE_t n=f_size(&l->f);
    bool ok=n<=MAX_FILE&&f_read(&l->f,next->raw,n,&got)==FR_OK&&got==n;
    return f_close(&l->f)==FR_OK&&ok&&decode(next,got);
}
static inline const char *save_encoded(Library *l,Song *scratch,int n,char name[13]){
    if(n<0)return "No event space for tempo";
    if(!n||n>MAX_FILE)return "Output exceeds 16 KiB";
    FRESULT r=f_mkdir("0:/MIDI");if(r!=FR_OK&&r!=FR_EXIST)return "SD unavailable";
    char path[32];
    for(int i=1;i<=9999;i++){
        snprintf(path,sizeof path,"0:/MIDI/EDIT%04d.MID",i);
        r=f_open(&l->f,path,FA_CREATE_NEW|FA_WRITE);
        if(r==FR_EXIST)continue;
        if(r!=FR_OK)return "Cannot create file";
        UINT k=0;
        bool ok=f_write(&l->f,scratch->raw,n,&k)==FR_OK&&k==(UINT)n&&f_sync(&l->f)==FR_OK;
        if(f_close(&l->f)!=FR_OK||!ok)return "Write failed - check SD";
        if(f_open(&l->f,path,FA_READ)!=FR_OK)return "Reopen failed";
        ok=f_size(&l->f)==(UINT)n;
        for(int pos=0;ok&&pos<n;){
            UINT want=n-pos>512?512:n-pos;
            ok=f_read(&l->f,scratch->e,want,&k)==FR_OK&&k==want&&!memcmp(scratch->raw+pos,scratch->e,k);
            pos+=want;
        }
        if(f_close(&l->f)!=FR_OK||!ok)return "Verify failed";
        strcpy(name,path+8);return "Saved and verified";
    }
    return "No free file name";
}
static inline const char *save_song(Library *l,Song *song,Song *scratch,char name[13]){
    return save_encoded(l,scratch,encode(song,scratch->raw),name);
}
