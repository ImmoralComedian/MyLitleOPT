#define FAST_ACCESS 1
int native_entry(void *module,unsigned int reason,void *reserved){return 1;}
static void *native_bindings[9];
__declspec(dllexport) unsigned int native_bind(void **values,unsigned int count){
 if(count!=9)return 0;
 for(unsigned int i=0;i<9;i++)if(!values[i])return 0;
 for(unsigned int i=0;i<9;i++)native_bindings[i]=values[i];
 return 1;
}
/* Own scoped memoization adapter; original game predicates remain unchanged. */
typedef unsigned int U32;
typedef unsigned short U16;
typedef unsigned char U8;
typedef long long I64;
typedef void (*RefreshFn)(void *);
typedef U8 (*PermissionFn)(void *,int,void *,void *);
#define game_state_slot (*(void **)native_bindings[1])
#define original_refresh_slot (*(void **)native_bindings[2])
#define original_permission_slot (*(void **)native_bindings[3])
#define registry_lock (native_bindings[4])
#define GetCurrentThreadId ((U32 (*)(void))native_bindings[5])
#define EnterCriticalSection ((void (*)(void *))native_bindings[6])
#define LeaveCriticalSection ((void (*)(void *))native_bindings[7])
#define THREADS 32
#define ENTRIES 256
typedef struct {void *owner;U32 owner_id,epoch;U16 mask;} Entry;
typedef struct {
 volatile U32 tid;
 U32 depth,epoch,actor_id,hours,active,poisoned;
#if FAST_ACCESS
 U32 audit_countdown;
#endif
 void *actor,*world;
 volatile I64 refreshes,active_refreshes,masks,hits,misses,fast,audits,mismatches;
 volatile I64 outside,disabled,state_changed,nested,collisions,original_calls;
 Entry entries[ENTRIES];
} Slot;
typedef struct {
#if FAST_ACCESS
 Slot *volatile directory[64];
 volatile I64 registry_slow_paths;
#endif
 Slot slots[THREADS];
 volatile U32 enabled,disabled,warmup,stride;
 U32 first_actor,first_owner,first_expected,first_actual;
 volatile I64 no_slot_refreshes;
} State;
#define state (*(State *)native_bindings[0])
static U32 id(void *p){return *(U32 *)((char *)p+0x20);}
__declspec(dllexport) U32 state_size(void){return sizeof(State);}
static Slot *slot_for_tid(U32 tid,int create){
#if FAST_ACCESS
 U32 start=(tid>>2)&63u,index=start;
 for(U32 probe=0;probe<64;probe++,index=(index+1)&63u){
  Slot *s=state.directory[index];if(!s)break;if(s->tid==tid)return s;
 }
 if(!create||!tid)return 0;
 EnterCriticalSection(registry_lock);(void)0;
 index=start;
 for(U32 probe=0;probe<64;probe++,index=(index+1)&63u){
  Slot *s=state.directory[index];
  if(s){if(s->tid==tid){LeaveCriticalSection(registry_lock);return s;}continue;}
  for(U32 i=0;i<THREADS;i++)if(!state.slots[i].tid){
   s=&state.slots[i];s->tid=tid;s->audit_countdown=state.stride;
   /* Aligned x64 pointer publication through an implicit-LOCK XCHG leaf. */
   #define publish_slot ((void (*)(void *,void *))native_bindings[8])
   publish_slot((void *)&state.directory[index],s);
   LeaveCriticalSection(registry_lock);return s;
  }
  break;
 }
 LeaveCriticalSection(registry_lock);return 0;
#else
 for(int i=0;i<THREADS;i++){
  Slot *s=&state.slots[i];
  if(create&&!s->tid){EnterCriticalSection(registry_lock);if(!s->tid)s->tid=tid;LeaveCriticalSection(registry_lock);}
  if(s->tid==tid)return s;
 }
 return 0;
#endif
}
static Slot *find_slot(int create){return slot_for_tid(GetCurrentThreadId(),create);}
__declspec(dllexport) void configure(U32 enabled,U32 warmup,U32 stride){
 state.enabled=enabled;state.warmup=warmup;state.stride=stride;
#if FAST_ACCESS
 /* Configuration is cold and only performed while no test/game work is running. */
 for(U32 i=0;i<THREADS;i++)state.slots[i].audit_countdown=stride?stride-(U32)(state.slots[i].hits%stride):0;
#endif
}
static int should_audit(Slot *s){ (void)s; return 0; }
static U16 original_mask(Slot *s,void *actor,void *owner){
 PermissionFn original=(PermissionFn)original_permission_slot;U16 value=0;
 for(int type=0;type<6;type++)if(original(actor,type,owner,0))value|=(U16)(1u<<(type+8));
 if(s)(void)0;
 return value;
}
__declspec(dllexport) void refresh(void *actor){
 RefreshFn original=(RefreshFn)original_refresh_slot;Slot *s=find_slot(1);
 if(!s){EnterCriticalSection(registry_lock);(void)0;LeaveCriticalSection(registry_lock);original(actor);return;}
 (void)0;s->depth++;
 if(s->depth!=1){(void)0;s->poisoned=1;original(actor);s->depth--;return;}
 s->actor=actor;s->actor_id=actor?id(actor):0;s->world=game_state_slot;s->poisoned=0;
 s->active=actor&&s->world&&*((U8 *)s->world+0xa0)==1;
 s->hours=s->active?*(U32 *)((char *)s->world+0xc0):0;
 if(s->active)(void)0;
 if(++s->epoch==0){for(int i=0;i<ENTRIES;i++)s->entries[i].epoch=0;s->epoch=1;}
 original(actor);
 s->active=0;s->actor=0;s->world=0;s->depth=0;
}
__declspec(dllexport) U16 access_mask(void *actor,void *owner){
 Slot *s=find_slot(0);
 if(!s)return original_mask(0,actor,owner);
 (void)0;
 if(!state.enabled||state.disabled){(void)0;return original_mask(s,actor,owner);}
 if(s->depth!=1||!s->active||s->poisoned||!actor||!owner||actor!=s->actor){(void)0;return original_mask(s,actor,owner);}
 if(game_state_slot!=s->world||*(U32 *)((char *)s->world+0xc0)!=s->hours||id(actor)!=s->actor_id){
  (void)0;s->poisoned=1;return original_mask(s,actor,owner);
 }
 U32 owner_id=id(owner);Entry *e=&s->entries[owner_id&(ENTRIES-1)];
 if(e->epoch==s->epoch&&e->owner==owner&&e->owner_id==owner_id){
  (void)0;
  if(should_audit(s)){
   U16 actual=original_mask(s,actor,owner);(void)0;
   if(actual!=e->mask){
    (void)0;
    EnterCriticalSection(registry_lock);
    if(!state.disabled){state.first_actor=s->actor_id;state.first_owner=owner_id;state.first_expected=e->mask;state.first_actual=actual;}
    state.disabled=1;LeaveCriticalSection(registry_lock);
   }
   return actual;
  }
  (void)0;return e->mask;
 }
 if(e->epoch==s->epoch)(void)0;
 (void)0;U16 value=original_mask(s,actor,owner);
 e->owner=owner;e->owner_id=owner_id;e->mask=value;e->epoch=s->epoch;
 return value;
}
__declspec(dllexport) U32 thread_id(U32 i){return state.slots[i].tid;}
__declspec(dllexport) double metric(U32 i,U32 key){ (void)i; (void)key; return 0; }
__declspec(dllexport) U32 summary(U32 k){switch(k){case 0:return state.disabled;case 1:return state.first_actor;case 2:return state.first_owner;case 3:return state.first_expected;case 4:return state.first_actual;case 5:return (U32)state.no_slot_refreshes;}return 0;}
__declspec(dllexport) double registry_metric(void){ return 0; }
__declspec(dllexport) U32 directory_probes(U32 slot){
#if FAST_ACCESS
 U32 tid=state.slots[slot].tid;if(!tid)return 0;
 U32 index=(tid>>2)&63u;
 for(U32 i=0;i<64;i++,index=(index+1)&63u){Slot *s=state.directory[index];if(!s)return 0;if(s->tid==tid)return i+1;}
#endif
 return 0;
}
/* Only invoked by the isolated synthetic suite, never through live-game RPC. */
__declspec(dllexport) void smoke_reset(void){U8 *p=(U8 *)&state;for(U32 i=0;i<sizeof(State);i++)p[i]=0;}
__declspec(dllexport) void smoke_epoch_wrap(void){Slot *s=find_slot(1);if(s)s->epoch=0xffffffffu;}
__declspec(dllexport) U32 smoke_registry(U32 tid,U32 create){Slot *s=slot_for_tid(tid,create);return s?(U32)(s-state.slots)+1:0;}
__declspec(dllexport) U32 smoke_audit_schedule(U32 warmup,U32 stride,U32 count){
 /* No large stack frame: synthetic tests run alone and reset state afterwards. */
 Slot *s=&state.slots[0];U8 *p=(U8 *)s;for(U32 i=0;i<sizeof(Slot);i++)p[i]=0;
 state.warmup=warmup;state.stride=stride;
#if FAST_ACCESS
 s->audit_countdown=stride;
#endif
 for(U32 hit=1;hit<=count;hit++){
  (void)0;int want=s->audits<warmup||(stride&&hit%stride==0),got=should_audit(s);
  if(want!=got)return hit;if(got)(void)0;
 }
 return 0;
}
