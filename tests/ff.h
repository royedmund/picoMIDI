// Single-file memory device for the host editor tests only.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef unsigned UINT,FSIZE_t;
typedef int FRESULT;
enum { FR_OK,FR_EXIST,FA_CREATE_ALWAYS=32,FA_CREATE_NEW=2,FA_WRITE=4,FA_READ=8,AM_DIR=16 };
typedef struct {int offset,slot;} FIL;
typedef int DIR;
typedef struct {char fname[13];int fattrib;} FILINFO;
static uint8_t disk[16384];static unsigned used,corrupt;
static int f_mkdir(const char*p){return strcmp(p,"0:/MIDI");}
static int f_opendir(DIR*d,const char*p){*d=0;return f_mkdir(p);}
static int f_readdir(DIR*d,FILINFO*i){strcpy(i->fname,(*d)++?"":"EDIT0001.MID");return 0;}
#define f_closedir(d) 0
static unsigned sizes[5];static uint8_t cfg[5][56];
static int f_open(FIL*f,const char*p,int mode){
    f->offset=0;f->slot=0;
    if(!strcmp(p,"0:/AXSC55A.CFG")||!strcmp(p,"0:/AXSC55B.CFG")){
        f->slot=p[9]=='A'?3:4;
        if(mode==FA_READ)return !sizes[f->slot];
        return mode!=(FA_CREATE_ALWAYS|FA_WRITE);
    }
    if(!strcmp(p,"0:/AXFB01A.CFG")||!strcmp(p,"0:/AXFB01B.CFG")){
        f->slot=p[9]=='A'?1:2;
        if(mode==FA_READ)return !sizes[f->slot];
        return mode!=(FA_CREATE_ALWAYS|FA_WRITE);
    }
    if(strcmp(p,"0:/MIDI/EDIT0001.MID"))return 9;
    if(mode==FA_READ)return !used;
    return used?FR_EXIST:mode!=(FA_CREATE_NEW|FA_WRITE);
}
#define f_size(f) ((f)->slot?sizes[(f)->slot]:used)
static int f_write(FIL*f,const void*p,unsigned n,UINT*k){
    if(f->slot){if(n>56)return 9;memcpy(cfg[f->slot],p,n);*k=sizes[f->slot]=n;return 0;}
    memcpy(disk,p,n);*k=used=n;return 0;
}
static int f_read(FIL*f,void*p,unsigned n,UINT*k){
    memcpy(p,(f->slot?cfg[f->slot]:disk)+f->offset,n);f->offset+=n;*k=n;if(corrupt)((uint8_t*)p)[0]^=1;return 0;
}
#define f_sync(f) 0
#define f_close(f) 0
