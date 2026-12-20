int native_entry(void *module,unsigned int reason,void *reserved){return 1;}
static void *native_bindings[6];
__declspec(dllexport) unsigned int native_bind(void **values,unsigned int count){
 if(count!=6)return 0;
 for(unsigned int i=0;i<6;i++)if(!values[i])return 0;
 for(unsigned int i=0;i<6;i++)native_bindings[i]=values[i];
 return 1;
}
/* Independent layered BFS over the live sector graph. No copied game code.
   Only two audited synchronous main-thread callsites use this replacement.
   Scratch is reused, answers and graph pointers are never cached between calls. */
typedef unsigned int U32;
typedef unsigned short U16;
typedef unsigned long long U64;
typedef U16 (*DistanceFn)(void *,void *,U16 *,U32 *,void **,U16 *);
#define N 4096
#define game_state_slot (*(void **)native_bindings[1])
#define system_db_slot (*(void **)native_bindings[2])
#define strict_original (*(void **)native_bindings[3])
#define loose_original (*(void **)native_bindings[4])
#define GetCurrentThreadId ((U32 (*)(void))native_bindings[5])
typedef struct {
 U32 marks[N]; U16 queue[N]; U32 epoch;
 U32 main_tid,enabled,disabled,busy,warmup,stride;
 volatile U64 calls,eligible,fast,compared,mismatches,unsupported,disabled_calls;
 volatile U64 visited,edges,reachable,unreachable,compared_reachable,compared_unreachable;
 U32 first_expected,first_actual,first_source,first_target;
} State;
#define state (*(State *)native_bindings[0])
static U32 u32(void *p,U32 o){return *(U32 *)((char *)p+o);}
static void *ptr(void *p,U32 o){return *(void **)((char *)p+o);}
__declspec(dllexport) U32 state_size(void){return sizeof(State);}
__declspec(dllexport) void configure(U32 tid,U32 enabled,U32 warmup,U32 stride){state.main_tid=tid;state.enabled=enabled;state.warmup=warmup;state.stride=stride;}

/* -1 means unsupported input: caller must execute the unchanged original. */
__declspec(dllexport) int solve(void *source,void *target,U16 *out,U32 *owner,void **sector,U16 *maximum,U32 allow_empty){
 void *game=game_state_slot,*db=system_db_slot;
 if(!game||!db||!source||!target||!out||!owner||!sector||!maximum)return -1;
 U32 n=(u32(db,0x24)+1u),capacity=u32(db,0x20);
 if(n<1||n>N||capacity<n)return -1;
 void *entries=ptr(db,0x18);if(!entries)return -1;
 U32 start=u32(source,8),goal=u32(target,8);
 /* Generation-bearing IDs and default/sentinel objects stay on original code. */
 if(start>=n||goal>=n||ptr(entries,start*16+8)!=source||ptr(entries,goal*16+8)!=target)return -1;
 U32 wanted_owner=*owner,wanted_sector=*sector?u32(*sector,8):0xffffffffu,limit=*maximum;
 U32 stamp=++state.epoch;
 if(!stamp){for(U32 i=0;i<N;i++)state.marks[i]=0;stamp=++state.epoch;}
 U32 head=0,tail=1,layer_end=1,distance=0;
 state.queue[0]=(U16)start;state.marks[start]=stamp;
 while(head<tail){
  /* FIFO nodes before layer_end all have the same depth. No per-node distances. */
  if(head==layer_end){distance++;layer_end=tail;}
  U32 at=state.queue[head++];(void)0;
  if(at==goal)return (int)distance;
  /* Preserve observed boundary: current depth is checked before expansion. */
  if(distance>limit)continue;
  void *node=ptr(entries,at*16+8);
  if(!node||u32(node,8)!=at)return -1;
  U32 count=u32(node,0x65c);void *links=ptr(node,0x650);
  if(count>256||(count&&!links))return -1;
  for(U32 k=0;k<count;k++){
   U32 ref=u32(links,k*0x20+8);(void)0;
   /* The original indexes its temporary nodes by signed low 16 bits. */
   int small=(short)(ref&65535u);if(small<0||(U32)small>=n)continue;
   if(ref>=n)return -1;
   if(state.marks[ref]==stamp)continue;
   void *next=ptr(entries,ref*16+8);
   if(!next||u32(next,8)!=ref)return -1;
   state.marks[ref]=stamp;
   if(u32(next,0x1598)!=wanted_owner)continue;
   U32 membership=u32(next,0x644);
   if(membership!=wanted_sector&&!(allow_empty&&membership==0xffffffffu))continue;
   if(tail>=N)return -1;
   state.queue[tail++]=(U16)ref;
  }
 }
 return 65535;
}

static U16 run(U32 allow,void *source,void *target,U16 *out,U32 *owner,void **sector,U16 *maximum){
 DistanceFn original=(DistanceFn)(allow?loose_original:strict_original);
 if(GetCurrentThreadId()!=state.main_tid||state.busy)return original(source,target,out,owner,sector,maximum);
 (void)0;
 if(!state.enabled||state.disabled){(void)0;return original(source,target,out,owner,sector,maximum);}
 state.busy=1;int value=solve(source,target,out,owner,sector,maximum,allow);state.busy=0;
 if(value<0){(void)0;return original(source,target,out,owner,sector,maximum);}
 (void)0;
 if(value==65535)(void)0;else (void)0;
 if(0){
  U16 before=*out,result=original(source,target,out,owner,sector,maximum);(void)0;
  if(result==65535)(void)0;else (void)0;
  if(result!=(U16)value||(result==65535?*out!=65535:*out!=before)){
   if(!state.mismatches){state.first_expected=result;state.first_actual=(U32)value;state.first_source=u32(source,8);state.first_target=u32(target,8);}
   (void)0;state.disabled=1;
  }
  return result;
 }
 (void)0;
 if(value==65535)*out=65535;
 return (U16)value;
}
__declspec(dllexport) U16 strict(void *a,void *b,U16 *o,U32 *c,void **s,U16 *m){return run(0,a,b,o,c,s,m);}
__declspec(dllexport) U16 loose(void *a,void *b,U16 *o,U32 *c,void **s,U16 *m){return run(1,a,b,o,c,s,m);}
__declspec(dllexport) double metric(U32 i){ (void)i; return 0; }
