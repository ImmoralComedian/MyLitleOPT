#include <stdint.h>
#include <stdatomic.h>
typedef int64_t *(*Efficiency)(uintptr_t,int64_t *,int32_t);
typedef int64_t *(*Fraction)(const unsigned char *,int64_t *);
typedef struct {
    uint32_t version,size;
    Efficiency efficiency;
    const int32_t *base_size;
    const int64_t *factor;
    Fraction fraction;
    const int64_t *threshold;
} Bindings;
static Bindings binding;
static unsigned configured;
typedef struct {
    _Atomic uint64_t sequence,key,factor,value;
} Slot;
static Slot cache[64];
int native_entry(void *module,unsigned reason,void *reserved){
    (void)module;(void)reason;(void)reserved;return 1;
}
__declspec(dllexport) unsigned configure(const Bindings *value){
    if(configured||!value||value->version!=1||value->size!=sizeof(Bindings)||
       !value->efficiency||!value->base_size||!value->factor||!value->fraction||!value->threshold)return 0;
    binding=*value;configured=1;return 1;
}
__declspec(dllexport) int64_t *bombard_efficiency(uintptr_t context,int64_t *out,int32_t count){
    int32_t base=*binding.base_size;
    if(count<=0||base<=0)return binding.efficiency(context,out,count);
    if(count<=base){*out=100000;return out;}
    uint64_t factor=(uint64_t)*binding.factor;
    uint64_t key=((uint64_t)(uint32_t)base<<32)|(uint32_t)count;
    Slot *slot=&cache[((key^factor)*UINT64_C(11400714819323198485))>>58];
    /* All fields are atomic, including during eviction. No reader waits. */
    uint64_t sequence=atomic_load(&slot->sequence);
    if(sequence&&!(sequence&1)){
        uint64_t saved_key=atomic_load(&slot->key);
        uint64_t saved_factor=atomic_load(&slot->factor);
        uint64_t value=atomic_load(&slot->value);
        if(sequence==atomic_load(&slot->sequence)&&saved_key==key&&saved_factor==factor){
            *out=(int64_t)value;return out;
        }
    }
    int64_t *result=binding.efficiency(context,out,count);
    if(*binding.base_size!=base||(uint64_t)*binding.factor!=factor)return result;
    sequence=atomic_load(&slot->sequence);
    if(!(sequence&1)&&sequence<=UINT64_MAX-2&&
       atomic_compare_exchange_strong(&slot->sequence,&sequence,sequence+1)){
        atomic_store(&slot->key,key);atomic_store(&slot->factor,factor);
        atomic_store(&slot->value,(uint64_t)*out);
        atomic_store(&slot->sequence,sequence+2);
    }
    return result;
}
__declspec(dllexport) int64_t *target_health(const unsigned char *army,int64_t *out){
    int64_t health=*(const int64_t *)(army+0x140);
    int64_t maximum=*(const int64_t *)(army+0x148);
    int64_t threshold=*binding.threshold;
    if(health<0||health>INT64_MAX/100000||maximum<=0||threshold<=0)
        return binding.fraction(army,out);
    unsigned __int128 left=(unsigned __int128)(uint64_t)health*100000;
    unsigned __int128 right=(unsigned __int128)(uint64_t)threshold*(uint64_t)maximum;
    /* Only installed at the single comparison-only call site, never as a
       generic ratio getter. Preserve its exact signed less-than result. */
    *out=threshold-(left<right);
    return out;
}
