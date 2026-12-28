// The SIO event kind identifies the number of bytes to send on UART1.
bool din_send(U kind,U a,U b,U c,bool verbose){
    (void)verbose;
    static const U lengths[]={0,0,2,3,3,1,2,3,3,3,3,3,2,2,3,1};
    if(kind>15||!lengths[kind])return false;
    send((U[]){a,b,c},lengths[kind]);
    return true;
}
int din_receive(U out[64],uint16_t *actual){
    static U msg[3],len,run;
    *actual=0;
    while(uart_is_readable(uart1)&&*actual<64){
        U b=uart_getc(uart1),kind=0;
        if(b>=248){memcpy(out+*actual,(U[]){15,b,0,0},4);*actual+=4;continue;}
        if(b>=128 && !(b==247&&run==240)){len=0;run=b;}
        if(!run)continue;
        if(!len && run<240 && b<128)msg[len++]=run;
        msg[len++]=b;
        if(run==240){
            if(b==247){kind=4+len;run=0;}
            else if(len==3)kind=4;
        }else if(run>=240){
            if(run==241||run==243){if(len==2)kind=2;}
            else if(run==242){if(len==3)kind=3;}
            else if(run==246||run==247)kind=5;
            else {len=run=0;continue;}
            if(kind)run=0;
        }else if(len==((run&224)==192?2:3))kind=run>>4;
        if(kind){
            U *p=out+*actual;memset(p,0,4);p[0]=kind;
            memcpy(p+1,msg,len);*actual+=4;len=0;
        }
    }
    return *actual?1:0;
}
