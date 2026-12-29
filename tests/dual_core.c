// Exercise the real mailbox and SD hand-off using independent threads.
#define STUDIO_HOST
#define STUDIO_THREADS
#define tight_loop_contents() ((void)0)
#include <pthread.h>
#include "../studio/studio.c"
static atomic_bool done;
static void *worker(void *unused){
    (void)unused;
    while(!atomic_load(&done)) studio_worker();
    return NULL;
}
static void issue(unsigned key){
    static unsigned phase;
    uint8_t packet[PD_SIZE];
    phase ^= 8;
    assert(studio_request(226|phase,key,packet));
    assert(packet[0]=='P' && packet[1]=='D' && packet[3]==226);
}
int main(void){
    pthread_t core;
    assert(!pthread_create(&core,NULL,worker,NULL));
    issue('?');issue(155);issue('W');issue('N');issue(9);issue(155);
    for(int i=0;i<500;i++)issue(i%50?0:'H');
    issue(27);
    assert(!studio_active() && used==34);
    atomic_store(&done,true);
    assert(!pthread_join(core,NULL));
    puts("PASS Studio concurrent PD1, SD and mode switching");
}
