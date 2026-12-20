/* BioGenesis127. Ordinary monthly progression is disabled. Saved script pulses
 * request one native stage transition: AI8 years, human5 years. Ship birth date
 * is deliberately irrelevant. Only the exact set_variable effect CALL is wired
 * to growth_command; all unrelated variable writes retain the native setter.
 * No timer, polling queue, counters, or persistent object pointers. */
#include <stdint.h>
#include <stddef.h>
typedef unsigned char B;
#define API __declspec(dllexport)
#define P(p,o) (*(B **)((B *)(p)+(o)))
#define U(p,o) (*(uint32_t *)((B *)(p)+(o)))
#define I(p,o) (*(int32_t *)((B *)(p)+(o)))
#define L(p,o) (*(int64_t *)((B *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
static B *image;
int native_entry(void *m,unsigned reason,void *reserved){return 1;}
API unsigned configure(B *base){if(!base||(image&&image!=base))return 0;image=base;return 1;}
typedef struct {B *project,*country,*definition;int stage;B result;} Entry;
typedef struct {uint32_t valid;unsigned in_rate,mode;B *country;uint32_t promoted;Entry entries[32];} Context;
typedef struct {uintptr_t owner;Context *context;} Slot;
static Slot slots[64];
static uintptr_t thread_id(void){uintptr_t id;__asm__("movq %%gs:0x48,%0":"=r"(id));return id;}
static Slot *thread_slot(uintptr_t id){return &slots[(id>>2)&63];}
static Context *current(void){uintptr_t id=thread_id();Slot *s=thread_slot(id);return __atomic_load_n(&s->owner,__ATOMIC_ACQUIRE)==id?s->context:0;}
static unsigned enabled(void){B *w=P(image,0x3359b98);return (U(image,0x3350420)&0x20000000)&&w&&w[0xa0]==1;}
static int equal(const char *a,const char *b){if(!a)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static const char *key_name(uint16_t key){
 B *rows=P(image,0x2ad97b8);if(!rows||key>=U(image,0x2ad97c4))return 0;
 B *r=rows+(size_t)key*48;return L(r,40)>15?(const char *)P(r,16):(const char *)(r+16);
}
static uint32_t find_key(const char *name){
 uint32_t n=U(image,0x2ad97c4);if(n>65535)return UINT32_MAX;
 for(uint32_t k=0;k<n;k++)if(equal(key_name((uint16_t)k),name))return k;
 return UINT32_MAX;
}
static int64_t value(B *map,uint32_t key){
 int64_t v=0;if(key==UINT32_MAX)return 0;
 FN(0x8923b0,int64_t *(*)(B *,int64_t *,uint16_t))(map,&v,(uint16_t)key);return v;
}
static void named_write(B *map,const char *name,int64_t v){
 B s[48]={0};size_t len=0;while(name[len])len++;
 P(s,16)=(B *)name;L(s,32)=(int64_t)len;L(s,40)=(int64_t)(len>15?len:16);
 FN(0x892700,void (*)(B *,B *,int64_t))(map,s,v);
}
static B *registered(uint32_t rva,uint32_t id,uint32_t idoff){
 B *db=P(image,rva);uint32_t i=id&0xffffff;
 if(!db||i>=U(db,0x20))return 0;
 B *p=P(P(db,0x18),(size_t)i*16+8);return p&&U(p,idoff)==id?p:0;
}
API void fleet_growth(B *fleet){
 /* The monthly caller retains its other work. No bioship traversal here. */
 if(!enabled())FN(0xd7f470,void (*)(B *))(fleet);
}
static B *plain_stage(B *project,int stage){
 if((U(project,0x30)&0x81)||U(project,0x12c)||stage<0||stage>=I(project,0x2c))return 0;
 B *def=P(P(project,0x20),(intptr_t)stage*0x110+8);
 if(!def||!(U(def,0x100)&0x40000)||I(def,0x3c4)||I(def,0x49c))return 0;
 return def;
}
API B growth_eligible(B *project,B *country,int stage,B *tooltip){
 B (*original)(B *,B *,int,B *)=FN(0xf3c190,B (*)(B *,B *,int,B *));Context *c=current();
 if(!c||!c->in_rate||image[0x339b42b])return original(project,country,stage,tooltip);
 B *def=tooltip?0:plain_stage(project,stage);if(!def){c->valid=0;return original(project,country,stage,tooltip);}
 uintptr_t h=((uintptr_t)project>>4)^((uintptr_t)country>>4)^(uint32_t)stage;
 unsigned index=(h^(h>>11))&31;uint32_t bit=(uint32_t)1<<index;Entry *e=&c->entries[index];
 if((c->valid&bit)&&e->project==project&&e->country==country&&e->definition==def&&e->stage==stage)return e->result;
 B result=original(project,country,stage,tooltip);*e=(Entry){project,country,def,stage,result};c->valid|=bit;return result;
}
API B *growth_rate(B *ship,B *out,B *modifiers,B *tooltip){
 Context *c=current();if(!c||!c->mode)return FN(0xdc54f0,B *(*)(B *,B *,B *,B *))(ship,out,modifiers,tooltip);
 L(out,0)=0;
 /* The original caller reads FE0 AFTER this callback. Erase old accumulated
    progress even for a locked stage or a just-promoted ship. */
 L(ship,0xfe0)=0;
 if(c->mode==8&&value(ship+0x278,c->promoted)==100000)return out;
 B *project=registered(0x3359b10,U(ship,0xa48),0x10);int stage=I(ship,0xa44);
 if(!project||stage<0||stage>=I(project,0x2c)-1||!P(project,0x20))return out;
 B *def=P(P(project,0x20),(size_t)stage*0x110+8);
 if(!def||!(U(def,0x100)&0x40000)||L(def,0xe78)<=0)return out;
 c->in_rate=1;B yes=growth_eligible(project,c->country,stage+1,0);c->in_rate=0;
 if(yes)L(out,0)=L(def,0xe78);
 return out;
}
API void growth_command(B *map,uint16_t key,int64_t v){
 FN(0x8924f0,void (*)(B *,uint16_t,int64_t))(map,key,v);
 if((v!=500000&&v!=800000)||!equal(key_name(key),"mlopt127_growth_command")||!enabled())return;
 /* Do not derive an object by subtracting an offset from an arbitrary scope.
    Compare against registered countries before dereferencing any candidate. */
 B *db=P(image,0x335a1e8),*country=0;
 if(!db||U(db,0x20)>65536)return;
 for(uint32_t i=0;i<U(db,0x20);i++){
  B *p=P(P(db,0x18),(size_t)i*16+8);
  if(p&&map==p+0x1f18&&(U(p,0x20)&0xffffff)==i){country=p;break;}
 }
 if(!country||!!country[0x361c]!=(v==500000))return;
 B *w=P(image,0x3359b98);int64_t hours=(int64_t)I(w,0xc0)-43800000;if(hours<0)return;
 int64_t day=hours/24;unsigned mode=(unsigned)(v/100000);
 const char *last=mode==5?"mlopt127_human_growth_day":"mlopt127_ai_growth_day";
 int64_t prior=value(map,find_key(last))/100000-1;
 if(prior>=0&&(day<prior||(mode==5?day/1800==prior/1800:day-prior<2880)))return;
 uintptr_t tid=thread_id(),empty=0;Slot *s=thread_slot(tid);
 if(!__atomic_compare_exchange_n(&s->owner,&empty,tid,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return;
 Context c;c.valid=0;c.in_rate=0;c.mode=mode;c.country=country;
 c.promoted=find_key("mlopt127_class_promoted");s->context=&c;
 /* Saved before any transition; the native setter is outside the hooked CALL.
    Reloads/control switches do not revive the consumed pulse. */
 named_write(map,last,(day+1)*100000);
 db=P(image,0x3357ba0);
 if(db&&U(db,0x20)<=1048576){
  uint32_t n=U(db,0x20),owner=U(country,0x20);
  for(uint32_t i=0;i<n;i++){
   B *fleet=P(P(db,0x18),(size_t)i*16+8);
   if(!fleet||(U(fleet,0x30)&0xffffff)!=i||U(fleet,0x448)!=owner||U(fleet,0x44c)!=owner)continue;
   c.valid=0;FN(0xd7f470,void (*)(B *))(fleet);
  }
 }
 s->context=0;__atomic_store_n(&s->owner,0,__ATOMIC_RELEASE);
}
