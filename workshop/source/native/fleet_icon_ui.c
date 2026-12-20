/* Own validated membership hints; never retain engine object pointers. */
#include <stdint.h>
#include <stdatomic.h>

enum { HINT_BITS=11, HINT_COUNT=1<<HINT_BITS, ICON_ID_OFFSET=0x438 };
_Alignas(64) static _Atomic(uint64_t) hints[HINT_COUNT];
_Static_assert(ATOMIC_LLONG_LOCK_FREE==2,"Hints must be lock-free on Win64");

int native_entry(void *module,unsigned int reason,void *reserved){
    (void)module;(void)reason;(void)reserved;return 1;
}
static uint32_t icon_id(const void *icon){
    return *(const uint32_t *)((const unsigned char *)icon+ICON_ID_OFFSET);
}
__declspec(dllexport) unsigned char contains(void *const *items,int32_t count,uint32_t id){
    if(count<=0)return 0;
    uint32_t slot=(id*UINT32_C(2654435761))>>(32-HINT_BITS);
    uint64_t hint=atomic_load_explicit(&hints[slot],memory_order_relaxed);
    uint32_t index=(uint32_t)hint;
    /* The list and object ID are current. A stale/colliding hint is only a miss. */
    if((uint32_t)(hint>>32)==id && index<(uint32_t)count && icon_id(items[index])==id)return 1;
    for(int32_t i=0;i<count;++i){
        if(icon_id(items[i])==id){
            atomic_store_explicit(&hints[slot],((uint64_t)id<<32)|(uint32_t)i,memory_order_relaxed);
            return 1;
        }
    }
    return 0;
}
