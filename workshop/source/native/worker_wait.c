/* Private per-worker signal: 0 idle, 1 waiting, 2 notification pending.
 * Queue contents, publication, worker count and task execution are unchanged.
 * No timers, statistics, allocations, persistent object maps or new threads. */
#include <stdint.h>
#include <stddef.h>
#define API __declspec(dllexport)
typedef unsigned char Byte;
typedef int (*WaitAddress)(volatile void *,void *,size_t,uint32_t);
typedef void (*WakeAddress)(void *);
static WaitAddress wait_address;
static WakeAddress wake_address;
API unsigned configure(WaitAddress wait,WakeAddress wake) {
    if(!wait || !wake || wait_address || wake_address)return 0;
    wait_address=wait;wake_address=wake;return 1;
}
API void wait_gate(Byte *gate) {
    Byte *state=gate+0x98;
    for(;;) {
        Byte observed=__atomic_load_n(state,__ATOMIC_ACQUIRE);
        if(observed==2) {
            if(__atomic_compare_exchange_n(state,&observed,0,0,
                   __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
        } else if(observed!=1) {
            __atomic_compare_exchange_n(state,&observed,1,0,
                __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
        } else {
            Byte expected=1;
            /* The comparison closes the signal-before-sleep race. A spurious
             * return is allowed and must recheck the state above. */
            wait_address(state,&expected,1,0xffffffffu);
        }
    }
}
API void wake_gate(Byte *gate) {
    Byte *state=gate+0x98;
    if(__atomic_exchange_n(state,2,__ATOMIC_ACQ_REL)==1)wake_address(state);
}
API void wake_pool(Byte *pool,int mode) {
    if(mode==0) {
        int count=*(int *)(pool+0x18);
        for(int i=0;i<count;i++) {
            Byte *gate=*(Byte **)pool+(size_t)i*0xa0;
            if(__atomic_load_n(gate+0x98,__ATOMIC_ACQUIRE)==1) {wake_gate(gate);return;}
        }
    } else if(mode!=1)return;
    int count=*(int *)(pool+0x18);
    for(int i=0;i<count;i++)wake_gate(*(Byte **)pool+(size_t)i*0xa0);
}
int native_entry(void *module,unsigned reason,void *reserved) {
    (void)module;(void)reason;(void)reserved;return 1;
}
