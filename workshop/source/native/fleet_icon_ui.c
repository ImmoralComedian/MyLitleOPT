/* Map icons: hint only a list index. Re-read the current full ID including
   its generation even on a hit. No negative or cross-frame answer cache. */
#include <stdint.h>
#include <stdatomic.h>

enum { HINT_COUNT=8192, ICON_ID_OFFSET=0x438 };
_Alignas(64) static _Atomic(uint16_t) hints[HINT_COUNT];
_Static_assert(ATOMIC_SHORT_LOCK_FREE==2,"Hints must be lock-free on Win64");
_Static_assert(sizeof(hints)==16384,"Existing private storage budget");
int native_entry(void *module,unsigned int reason,void *reserved){
    (void)module;(void)reason;(void)reserved;return 1;
}
static uint32_t icon_id(const void *icon){
    return *(const uint32_t *)((const unsigned char *)icon+ICON_ID_OFFSET);
}
__declspec(dllexport) unsigned char contains(void *const *items,int32_t count,uint32_t id){
    if(count<=0)return 0;
    /* The low bits separate live registry slots within the first 8192.
       Larger registries and generation changes may collide without changing
       the answer. Indices above UINT16_MAX take the linear route. */
    unsigned slot=id&(HINT_COUNT-1);
    uint32_t index=atomic_load_explicit(hints+slot,memory_order_relaxed);
    if(index<(uint32_t)count&&icon_id(items[index])==id)return 1;
    int32_t i=0;
    for(;count-i>=4;i+=4){
        if(icon_id(items[i])==id)goto found;
        if(icon_id(items[i+1])==id){i++;goto found;}
        if(icon_id(items[i+2])==id){i+=2;goto found;}
        if(icon_id(items[i+3])==id){i+=3;goto found;}
    }
    for(;i<count;++i)if(icon_id(items[i])==id)goto found;
    return 0;
found:
    if(i<=UINT16_MAX)atomic_store_explicit(hints+slot,(uint16_t)i,memory_order_relaxed);
    return 1;
}
