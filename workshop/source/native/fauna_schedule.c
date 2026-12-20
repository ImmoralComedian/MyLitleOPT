/* Grand Archive biology only, exact Stellaris 4.6.0 call adapters.
   No object cache, catch-up loop, counters, threads or saved-state changes. */
#include <stdint.h>
typedef unsigned char B;
#define API __declspec(dllexport)
#define P(p,o) (*(B **)((B *)(p)+(o)))
#define U(p,o) (*(uint32_t *)((B *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
static B *image;
int native_entry(void *m,unsigned r,void *v){return 1;}
API unsigned configure(B *base){if(!base||(image&&image!=base))return 0;image=base;return 1;}

/* -1 preserves native behavior outside the active, licensed simulation.
   The game's observed day counter is absolute 360-day calendar time. */
static int pulse(void){
    if(!(U(image,0x3350420)&0x08000000)||image[0x339b42b])return -1;
    B *world=P(image,0x3359b98);
    if(!world||world[0xa0]!=1)return -1;
    return U(world,0xc4)%360==0;
}
API void vivarium_growth(B *module){
    if(pulse())FN(0x881590,void (*)(B *))(module);
}
API void vivarium_breed(B *module){
    if(pulse())FN(0x882470,void (*)(B *))(module);
}
API void fleet_growth(B *fleet){
    if(pulse())FN(0xd7fbb0,void (*)(B *))(fleet);
}
/* Keep native availability, then permit one next-stage transition on the
   common pulse. Original callers retain merge counts, capacity and deletion.
   These are simulation CALL replacements, never global/UI entry hooks. */
API B *vivarium_age(B *out,B *holder,B *timestamp,B *owner,B vivarium,int64_t rate){
    B *result=FN(0xbc15d0,B *(*)(B *,B *,B *,B *,B,int64_t))(out,holder,timestamp,owner,vivarium,rate);
    if(pulse()==1&&result[0])U(result,4)=0;
    return result;
}
API B *fleet_age(B *out,B *ship){
    B *result=FN(0xbc1860,B *(*)(B *,B *))(out,ship);
    if(pulse()==1&&result[0])U(result,4)=0;
    return result;
}
