/* Non-combat component update. One current scan supplies the three modifier values. */
#include <stdint.h>
#include <emmintrin.h>

#define API __declspec(dllexport)
#define SCALE INT64_C(100000)
typedef unsigned char Byte;
typedef void (*Update)(Byte *, const Byte *);
typedef struct { int row[3]; } Positions;
static struct {
    Update original;
    void (*launch)(Byte *, Byte *, Byte *);
    const int64_t *battle_factor;
    int32_t (*capacity)(int32_t, const Byte *);
    Byte *const *registry;
    Byte *const *fallback;
    Byte *const *metadata;
    const void *getter;
} bindings;

int native_entry(void *module, unsigned reason, void *unused) { return 1; }
static Byte *ptr(const Byte *p) { return *(Byte *const *)p; }
static int32_t i32(const Byte *p) { return *(const int32_t *)p; }
static int64_t i64(const Byte *p) { return *(const int64_t *)p; }

API unsigned hangar_configure(void *const *args, unsigned count) {
    if (!args || count != 8) return 0;
    for (unsigned i=0; i<count; i++) if (!args[i]) return 0;
    /* Configured once, on startup, before any calls can enter the adapter. */
    if (bindings.original)
        return bindings.original == (Update)args[0] && bindings.registry == args[1] &&
               bindings.fallback == args[2] && bindings.metadata == args[3] && bindings.getter == args[4] && bindings.launch == (void (*)(Byte *, Byte *, Byte *))args[5] && bindings.battle_factor == args[6] && bindings.capacity == (int32_t (*)(int32_t, const Byte *))args[7];
    bindings.launch=(void (*)(Byte *, Byte *, Byte *))args[5]; bindings.battle_factor=args[6];
    bindings.capacity=(int32_t (*)(int32_t, const Byte *))args[7];
    bindings.registry=args[1]; bindings.fallback=args[2];
    bindings.metadata=args[3]; bindings.getter=args[4]; bindings.original=(Update)args[0];
    return 1;
}

static Byte *current_table(Byte *slot) {
    Byte *registry=*bindings.registry;
    Byte *object=0;
    if (registry) {
        uint32_t id=(uint32_t)i32(ptr(slot+0x18)+0x80);
        uint32_t index=id & 0xffffffu;
        if (index < (uint32_t)i32(registry+0x20)) {
            object=ptr(ptr(registry+0x18)+(uintptr_t)index*16+8);
            if (object && (uint32_t)i32(object+0x18)!=id) object=0;
        }
    }
    if (!object) object=*bindings.fallback;
    Byte *receiver=object+0x40;
    if (ptr(ptr(receiver)+0x90)!=bindings.getter) return 0;
    /* The certified getter consists only of LEA receiver+0xb48 and RET. */
    return receiver+0xb48;
}

static void keep(Positions *p, uint32_t id, int row) {
    uint32_t key=id-447u;
    if (key<3 && p->row[key]<0) p->row[key]=row;
}

static Positions scan(const uint32_t *ids, int n) {
    Positions p={{-1,-1,-1}};
    int i=0;
    const __m128i first=_mm_set1_epi32(447);
    const __m128i pair=_mm_set1_epi32(224);
    for (; i<=n-4; i+=4) {
        __m128i v=_mm_loadu_si128((const __m128i *)(ids+i));
        __m128i matches=_mm_or_si128(_mm_cmpeq_epi32(v,first),_mm_cmpeq_epi32(_mm_srli_epi32(v,1),pair));
        if (_mm_movemask_epi8(matches)) {
            for (int j=0; j<4; j++) keep(&p,ids[i+j],i+j);
            if (p.row[0]>=0 && p.row[1]>=0 && p.row[2]>=0) return p;
        }
    }
    for (; i<n; i++) keep(&p,ids[i],i);
    return p;
}

static int64_t read_value(const Byte *table, const Byte *meta, int row, int key) {
    if (row<0) return 0;
    int64_t value=i64(ptr(table+0x38)+(uintptr_t)row*16);
    if ((i32(meta+(uintptr_t)key*0xb0+0xa8)&32)!=0) {
        if (value<0) return 0;
        if (value>SCALE) return SCALE;
    }
    return value;
}

typedef struct { int64_t increment, capacity, limit; } HangarRates;
static int resolve_hangar_rates(Byte *slot, const Byte *table, HangarRates *rates) {
    int n=i32(table+0x1c);
    if (n<0) return 0;
    Positions p=scan((const uint32_t *)ptr(table+0x10),n);
    Byte *meta=*bindings.metadata;
    int64_t regen=read_value(table,meta,p.row[0],447);
    int64_t extra=read_value(table,meta,p.row[1],448);
    int64_t factor=read_value(table,meta,p.row[2],449);
    int64_t minimum=i64(meta+0x13550);
    Byte *definition=ptr(slot+8);
    int64_t rate=i64(definition+0x1178);
    int64_t base=i32(definition+0x1170);
    /* Outside these bounds the engine also defines wrapping fixed-point
       arithmetic. Hand the complete, still untouched update back to it. */
    if (regen < -SCALE || regen>3000000 || factor < -SCALE || factor>3000000 ||
        minimum>3100000 || extra < -INT64_C(100000000000000) || extra>INT64_C(100000000000000) ||
        rate<0 || rate>1000000000 || base<0 || base>1000000) return 0;
    int64_t multiplier=SCALE+factor;
    if (multiplier<minimum) multiplier=minimum;
    int64_t scaled_capacity=base*multiplier+extra;
    if (scaled_capacity<0 || scaled_capacity/SCALE>INT32_MAX) return 0;
    int64_t capacity=(scaled_capacity/SCALE)*SCALE;
    int64_t increment=(rate*(SCALE+regen)/SCALE)/10;
    rates->increment=increment; rates->capacity=capacity;
    rates->limit=i64(definition+0x1180);
    return 1;
}


#include <stdatomic.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define FLEET_SLOTS 65536u
typedef void (*ShipVisit)(Byte *);
typedef Byte **(*FleetLookup)(Byte *, Byte **, const uint32_t *);
typedef uint32_t (*ThreadId)(void);

static struct {
    ShipVisit world_step, ship_visit;
    FleetLookup lookup;
    Byte *const *world, *const *fleets, *const *fallback;
    Byte *map;
    const void *ship_gate, *fleet_gate, *ship_leaf;
    ThreadId thread_id;
} fleet_api;


/* Calendar in game hours. The original full ship id includes its generation. */
#define GAME_EPOCH_HOURS 43800000
#define DAYS_PER_MONTH 30u
#define BATTLE_POLL_DAYS 5u
#define STEPS_PER_MONTH 300u

typedef struct {
    uint64_t stamp;
    const Byte *ship;
    uint32_t timeline, weapon_day, battle_day, equipment_month, paid_day;
    uint8_t armed, fighting, hangar, warming;
} ShipSchedule;
_Static_assert(sizeof(ShipSchedule) == 40, "Private release observation layout");

static ShipSchedule ship_schedule[FLEET_SLOTS];
static _Atomic uint32_t map_hints[FLEET_SLOTS];
static _Atomic uint32_t phase_owner;
static _Atomic uintptr_t active_thread;
static struct {
    const Byte *world, *registry;
    int32_t hours, subtick;
    uint32_t day, month, timeline;
    unsigned usable, supply;
} phase;

typedef struct { Byte *ship, *fleet; uint8_t combat; } MountContext;
enum { TIMER_RUNNING=1, NATIVE_RATES=2, CHECK_RATES=4 };
typedef struct { const Byte *ship; unsigned supply, check, needs; } VisitScope;
static VisitScope visit_scope;

static void clear_ship_dates(void) {
    for (unsigned i=0; i<FLEET_SLOTS; ++i) ship_schedule[i].stamp=0;
}

static void begin_ship_day(Byte *world) {
    phase.usable=phase.supply=0;
    if (!world || world!=*fleet_api.world || world[0xa0]!=1) {
        phase.world=0;
        return;
    }
    int32_t tick=i32(world+8), hours=i32(world+0xc0);
    if ((uint32_t)tick>=10 || hours<GAME_EPOCH_HOURS) { phase.world=0; return; }
    Byte *registry=*fleet_api.fleets;
    unsigned same_world=world==phase.world && registry==phase.registry;
    unsigned next_day=same_world && tick==0 && phase.subtick==9 && (int64_t)hours-phase.hours==24;
    unsigned continuous=next_day || (same_world && tick==phase.subtick+1 && hours==phase.hours);
    if (!continuous && ++phase.timeline==0) { clear_ship_dates(); phase.timeline=1; }
    if (!continuous || next_day) {
        if (++phase.day==0) { clear_ship_dates(); phase.day=1; }
        unsigned calendar_day=(unsigned)(hours-GAME_EPOCH_HOURS)/24u;
        phase.month=calendar_day/DAYS_PER_MONTH;
        /* A load or replay at the same date cannot pay out a second time. */
        phase.supply=next_day && calendar_day%DAYS_PER_MONTH==0;
    }
    phase.world=world; phase.registry=registry; phase.hours=hours; phase.subtick=tick;
    phase.usable=1;
}

API void fleet_world_step(Byte *world) {
    uint32_t tid=fleet_api.thread_id(), owner=atomic_load_explicit(&phase_owner,memory_order_relaxed);
    if (!owner && tid) {
        atomic_compare_exchange_strong_explicit(&phase_owner,&owner,tid,memory_order_relaxed,memory_order_relaxed);
        owner=atomic_load_explicit(&phase_owner,memory_order_relaxed);
    }
    if (!tid || tid!=owner) { fleet_api.world_step(world); return; }
    uintptr_t current=(uintptr_t)NtCurrentTeb();
    if (atomic_load_explicit(&active_thread,memory_order_relaxed)==current) {
        if (world==phase.world && i32(world+8)==phase.subtick && i32(world+0xc0)==phase.hours) {
            fleet_api.world_step(world);
        } else {
            atomic_store_explicit(&active_thread,0,memory_order_release);
            fleet_api.world_step(world);
            atomic_store_explicit(&active_thread,current,memory_order_release);
        }
        return;
    }
    begin_ship_day(world);
    atomic_store_explicit(&active_thread,phase.usable?current:0,memory_order_release);
    fleet_api.world_step(world);
    atomic_store_explicit(&active_thread,0,memory_order_release);
}

API unsigned fleet_configure(void *const *args, unsigned count) {
    if (!args || count!=11) return 0;
    for (unsigned i=0; i<count; ++i) if (!args[i]) return 0;
    if (fleet_api.world_step)
        return fleet_api.world_step==(ShipVisit)args[0] && fleet_api.ship_visit==(ShipVisit)args[1]
            && fleet_api.lookup==(FleetLookup)args[2] && fleet_api.world==args[3]
            && fleet_api.fleets==args[4] && fleet_api.fallback==args[5] && fleet_api.map==args[6]
            && fleet_api.ship_gate==args[7] && fleet_api.fleet_gate==args[8]
            && fleet_api.ship_leaf==args[9] && fleet_api.thread_id==(ThreadId)args[10];
    fleet_api.ship_visit=(ShipVisit)args[1]; fleet_api.lookup=(FleetLookup)args[2];
    fleet_api.world=args[3]; fleet_api.fleets=args[4]; fleet_api.fallback=args[5]; fleet_api.map=args[6];
    fleet_api.ship_gate=args[7]; fleet_api.fleet_gate=args[8]; fleet_api.ship_leaf=args[9];
    fleet_api.thread_id=(ThreadId)args[10]; fleet_api.world_step=(ShipVisit)args[0];
    return 1;
}


static Byte *current_fleet(const Byte *ship) {
    Byte *registry=*fleet_api.fleets;
    uint32_t id=(uint32_t)i32(ship+0xa58), index=id&0xffffffu;
    if (registry && index<(uint32_t)i32(registry+0x20)) {
        Byte *fleet=ptr(ptr(registry+0x18)+(uintptr_t)index*16+8);
        if (fleet && (uint32_t)i32(fleet+0x30)==id) return fleet;
    }
    return *fleet_api.fallback;
}


/* Use the current stock, timer and native launch callback. The monthly amount
   uses the rate and combat multiplier in effect when the payment is made. */
static unsigned monthly_hangar(Byte *slot, const MountContext *context, unsigned supply, unsigned check) {
    HangarRates rates;
    int64_t credit=0;
    Byte *table=0;
    if (supply || check) {
        table=current_table(slot);
        int64_t battle_factor=context->combat ? *bindings.battle_factor : SCALE;
        if (!table || battle_factor<0 || battle_factor>3100000 ||
            !resolve_hangar_rates(slot,table,&rates)) {
            bindings.original(slot,(const Byte *)context);
            return NATIVE_RATES;
        }
        if (supply) credit=(rates.increment*battle_factor/SCALE)*STEPS_PER_MONTH;
    }
    int64_t limit=i64(ptr(slot+8)+0x1180);
    int64_t timer=i64(slot+0x28);
    if (context->combat && i64(slot+0x20)>=SCALE && timer>=limit) {
        bindings.launch(context->fleet+0x930,context->ship,slot);
        *(uint64_t *)(slot+0x20)-=(uint64_t)SCALE;
        limit=i64(ptr(slot+8)+0x1180);
        *(uint64_t *)(slot+0x28)-=(uint64_t)limit;
        timer=i64(slot+0x28);
        /* A launch can change the modifier list or replace the definition. */
        if (supply) rates.capacity=(int64_t)bindings.capacity(i32(ptr(slot+8)+0x1170),table)*SCALE;
    }
    if (supply) {
        int64_t stock=i64(slot+0x20);
        *(int64_t *)(slot+0x20)=stock>=rates.capacity-credit ? rates.capacity : stock+credit;
    }
    int64_t next=(int64_t)((uint64_t)timer+10000u);
    *(int64_t *)(slot+0x28)=next<limit ? next : limit;
    return next<limit ? TIMER_RUNNING : 0;
}

API void hangar_fused(Byte *slot, const Byte *context) {
    if ((uintptr_t)NtCurrentTeb()!=atomic_load_explicit(&active_thread,memory_order_acquire)) {
        bindings.original(slot,context);
        return;
    }
    const Byte *ship=ptr(context);
    if (!ship || visit_scope.ship!=ship) {
        /* A gunship can be refitted between inventories. Its original gun
           visitor can see that new hangar before the next monthly check. */
        if (ship) {
            uint32_t id=(uint32_t)i32(ship+0x18);
            const ShipSchedule *row=&ship_schedule[id&(FLEET_SLOTS-1)];
            uint64_t stamp=((uint64_t)phase.day<<32)|id;
            if (row->stamp==stamp && row->ship==ship && row->fighting && !row->hangar) return;
        }
        bindings.original(slot,context);
        return;
    }
    visit_scope.needs|=monthly_hangar(slot,(const MountContext *)context,visit_scope.supply,visit_scope.check);
}

/* The original visitor executes weapons and launches against current game
   state. Keep it live for all ten steps after the five-day poll finds combat. */
static int scan_sections(Byte *ship, ShipSchedule *row, unsigned weapons, unsigned hangars) {
    Byte *const *sections=(Byte *const *)ptr(ship+0xa70);
    int32_t count=i32(ship+0xa7c);
    if (count<0 || (count && !sections)) return 0;
    unsigned armed=0, mounted=0;
    for (int32_t i=0; i<count; ++i) {
        const Byte *section=sections[i];
        if (!section) return 0;
        if (weapons) armed|=i32(section+0x64)>0;
        if (hangars) mounted|=i32(section+0x7c)>0;
        if ((!weapons || armed) && (!hangars || mounted)) break;
    }
    if (weapons) { row->armed=(uint8_t)armed; row->weapon_day=phase.day; }
    if (hangars) {
        row->hangar=(uint8_t)mounted; row->equipment_month=phase.month;
        row->warming=mounted ? CHECK_RATES : 0;
    }
    return 1;
}

static int refresh_ship(Byte *ship, ShipSchedule *row, uint64_t stamp) {
    unsigned fresh=!row->stamp || row->ship!=ship || row->timeline!=phase.timeline ||
        (uint32_t)row->stamp!=(uint32_t)stamp;
    unsigned equipment=fresh || row->equipment_month!=phase.month;
    unsigned poll=fresh || phase.day-row->battle_day>=(row->fighting?1u:BATTLE_POLL_DAYS);
    if (poll || equipment) {
        Byte *fleet=current_fleet(ship);
        if (!fleet || ptr(ptr(ship+0x20)+0x70)!=fleet_api.ship_gate ||
            ptr(ptr(ship+0x40)+0x308)!=fleet_api.ship_leaf ||
            ptr(ptr(fleet+0x18)+0x20)!=fleet_api.fleet_gate) return 0;
        unsigned fighting=row->fighting;
        if (poll) fighting=i32(ptr(fleet+0x810)+0x32c)!=0 && i32(fleet+0x7b4)!=0;
        if ((equipment || fighting) && !scan_sections(ship,row,equipment || fighting,equipment)) return 0;
        if (!fresh && row->fighting && !fighting && row->hangar) row->warming|=TIMER_RUNNING;
        if (poll) { row->battle_day=phase.day; row->fighting=(uint8_t)fighting; }
        if (fresh) row->paid_day=0;
    }
    row->ship=ship; row->timeline=phase.timeline; row->stamp=stamp;
    return 1;
}

static unsigned visit_peace_hangars(Byte *ship, unsigned supply, unsigned check) {
    MountContext context={ship,current_fleet(ship),0};
    unsigned warm=0;
    int32_t count=i32(ship+0xa7c);
    for (int32_t i=0; i<count; ++i) {
        const Byte *section=ptr(ptr(ship+0xa70)+(uintptr_t)i*8);
        int32_t mounts=i32(section+0x7c);
        for (int32_t j=0; j<mounts; ++j) {
            /* A modded getter on the original fallback can replace the vector. */
            Byte *slot=ptr(ptr(section+0x70)+(uintptr_t)j*8);
            warm|=monthly_hangar(slot,&context,supply,check);
        }
    }
    return warm;
}

static __attribute__((noinline)) void visit_ready150(Byte *ship,ShipSchedule *row,uint64_t stamp) {
    unsigned supply=phase.supply && row->paid_day!=phase.day;
    if (supply) row->paid_day=phase.day;
    if (row->fighting) {
        if (!row->hangar) {
            if (row->armed) fleet_api.ship_visit(ship);
            return;
        }
        VisitScope previous=visit_scope;
        visit_scope=(VisitScope){ship,supply,row->warming & (CHECK_RATES|NATIVE_RATES),0};
        fleet_api.ship_visit(ship);
        if (row->stamp==stamp && row->ship==ship) row->warming=(uint8_t)visit_scope.needs;
        visit_scope=previous;
    } else if (row->hangar && (supply || row->warming)) {
        unsigned needs=visit_peace_hangars(ship,supply,row->warming & (CHECK_RATES|NATIVE_RATES));
        if (row->stamp==stamp && row->ship==ship) row->warming=(uint8_t)needs;
    }
}

static __attribute__((always_inline)) inline unsigned visit_current150(Byte *ship) {
    if ((uintptr_t)NtCurrentTeb()!=atomic_load_explicit(&active_thread,memory_order_acquire)) {
        fleet_api.ship_visit(ship);
        return 1;
    }
    uint32_t id=(uint32_t)i32(ship+0x18);
    uint64_t stamp=((uint64_t)phase.day<<32)|id;
    ShipSchedule *row=&ship_schedule[id&(FLEET_SLOTS-1)];
    if ((row->stamp!=stamp || row->ship!=ship) && !refresh_ship(ship,row,stamp)) {
        fleet_api.ship_visit(ship);
        return 1;
    }
    if (!phase.supply && !row->fighting && !row->hangar) return 0;
    visit_ready150(ship,row,stamp);
    return 1;
}

API void fleet_ship_visit(Byte *ship) {
    if ((uintptr_t)NtCurrentTeb()!=atomic_load_explicit(&active_thread,memory_order_acquire)) {
        fleet_api.ship_visit(ship);
        return;
    }
    uint32_t id=(uint32_t)i32(ship+0x18);
    uint64_t stamp=((uint64_t)phase.day<<32)|id;
    ShipSchedule *row=&ship_schedule[id&(FLEET_SLOTS-1)];
    if ((row->stamp!=stamp || row->ship!=ship) && !refresh_ship(ship,row,stamp)) {
        fleet_api.ship_visit(ship);
        return;
    }
    unsigned supply=phase.supply && row->paid_day!=phase.day;
    if (supply) row->paid_day=phase.day;
    if (row->fighting) {
        if (!row->hangar) {
            if (row->armed) fleet_api.ship_visit(ship);
            return;
        }
        VisitScope previous=visit_scope;
        visit_scope=(VisitScope){ship,supply,row->warming & (CHECK_RATES|NATIVE_RATES),0};
        fleet_api.ship_visit(ship);
        if (row->stamp==stamp && row->ship==ship) row->warming=(uint8_t)visit_scope.needs;
        visit_scope=previous;
    } else if (row->hangar && (supply || row->warming)) {
        unsigned needs=visit_peace_hangars(ship,supply,row->warming & (CHECK_RATES|NATIVE_RATES));
        if (row->stamp==stamp && row->ship==ship) row->warming=(uint8_t)needs;
    }
}

static __attribute__((noinline)) Byte **learn_fleet_row(Byte *map, Byte **out, const uint32_t *key) {
    Byte **result=fleet_api.lookup(map,out,key);
    Byte *base=ptr(map+8);
    uint32_t mask=(uint32_t)i32(map+0x14);
    if (mask>0xffffff || !base) return result;
    uint32_t extent=mask+1+map[0x18];
    uintptr_t delta=(uintptr_t)*out-(uintptr_t)base;
    if (delta<(uintptr_t)extent*192) {
        _Atomic uint32_t *entry=&map_hints[*key&(FLEET_SLOTS-1)];
        atomic_store_explicit(entry,(uint32_t)(delta/192)+1,memory_order_relaxed);
    }
    return result;
}

API Byte **fleet_record_lookup(Byte *map, Byte **out, const uint32_t *key) {
    if (map!=fleet_api.map) return fleet_api.lookup(map,out,key);
    uint32_t value=*key;
    uint32_t index=atomic_load_explicit(&map_hints[value&(FLEET_SLOTS-1)],memory_order_relaxed)-1;
    uint32_t mask=(uint32_t)i32(map+0x14);
    Byte *base=ptr(map+8);
    if (mask<=0xffffff && index<mask+1+map[0x18] && base) {
        Byte *row=base+(uintptr_t)index*192;
        if ((uint32_t)i32(row+8)==value && row[4]) { *out=row; return out; }
    }
    return learn_fleet_row(map,out,key);
}


/* Stellaris 4.6.0 fleet-substep specializations. The engine still owns both
   snapshots. Objects, virtual gates and callback order stay live. */
#include <emmintrin.h>

static Byte *walk_base;
API unsigned world_configure(Byte *base) {
    if (!base || (walk_base && walk_base!=base)) return 0;
    walk_base=base;
    return 1;
}

typedef unsigned char (*ObjectGate)(Byte *);
typedef void (*IdsInsert)(Byte *,int32_t,const uint32_t *,int32_t);
typedef void *(*NativeCopy)(void *,const void *,uintptr_t);
typedef void (*AppendShip)(Byte *,Byte **);
typedef Byte *(*MoveFrame)(Byte *,Byte *);
typedef unsigned char (*PollWorld)(Byte *,unsigned char);

static int separate(const void *a,const void *b,uintptr_t length) {
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return (x<y ? y-x : x-y)>=length;
}

API void world_fleet_copy(Byte *vec,int32_t at,const uint32_t *source,int32_t count) {
    uint32_t *dest=(uint32_t *)ptr(vec+8);
    if (at || i32(vec+20) || count<0 || count>i32(vec+16) ||
        (count && (!source || !dest))) {
        ((IdsInsert)(walk_base+0x21d6c0))(vec,at,source,count);
        return;
    }
    uintptr_t size=(uintptr_t)(uint32_t)count*4;
    if (size && dest!=source) {
        ((NativeCopy)(walk_base+0x21ef860))(dest,source,size);
    }
    *(int32_t *)(vec+20)=count;
}

static inline Byte *world_resolve(uint32_t id,Byte *registry,Byte *const *fallback,unsigned object_id) {
    uint32_t slot=id&0xffffffu;
    if (registry && slot<(uint32_t)i32(registry+0x20)) {
        Byte *object=ptr(ptr(registry+0x18)+(uintptr_t)slot*16+8);
        if (object && (uint32_t)i32(object+object_id)==id) return object;
    }
    return *fallback;
}

API void world_fleet_pass(Byte *world,int32_t count) {
    for (int32_t i=0;i<count;i++) {
        Byte *registry=ptr(walk_base+0x3357ba0);
        Byte *const *fallback=(Byte *const *)(walk_base+0x3358130);
        Byte *fleet=registry ? world_resolve(((uint32_t *)ptr(walk_base+0x2a35830))[i],
                                             registry,fallback,0x30) : *fallback;
        ObjectGate valid=(ObjectGate)ptr(ptr(fleet+0x18)+0x20);
        if ((Byte *)valid!=walk_base+0x1c9600 && !valid(fleet+0x18)) continue;
        if ((uint32_t)i32(fleet+0x1268)&(1u<<21)) continue;
        int32_t clock=i32(fleet+0x32c);
        if (clock) {
            int32_t interval=i32(fleet+0x134c);
            int32_t age=(int32_t)((uint32_t)clock-(uint32_t)i32(fleet+0x1340));
            if (interval>0 && interval>=age) continue;
        }
        unsigned kind=(uint32_t)i32(ptr(fleet+0x810)+0x690);
        /* Four native branches return before the first simulation operation. */
        if ((kind&~5u)==0) continue;
        /* Without recipients, pending notification, current contacts or
           candidates the stock routine only resolves an unused system ID. */
        if (!i32(fleet+0x904) && !fleet[0x908] &&
            !i32(fleet+0x7b4) && !i32(fleet+0x8ec)) continue;
        ((void (*)(Byte *))(walk_base+0xe97860))(fleet+0x798);
    }
}

API void world_ship_collect(Byte *world) {
    const uint32_t *ids=(const uint32_t *)ptr(world+0x338);
    int32_t count=i32(world+0x344);
    Byte *vec=walk_base+0x2a357f8;
    for (int32_t i=0;i<count;i++) {
        Byte *ship=world_resolve(ids[i],ptr(walk_base+0x335a1c8),
                                (Byte *const *)(walk_base+0x33587a8),0x18);
        ObjectGate gate=(ObjectGate)ptr(ptr(ship)+0x20);
        if ((Byte *)gate!=walk_base+0x1c9600 && !gate(ship)) continue;
        int32_t n=i32(vec+20);
        if ((uint32_t)n<(uint32_t)i32(vec+16)) {
            ((Byte **)ptr(vec+8))[n]=ship;
            *(int32_t *)(vec+20)=n+1;
        } else {
            ((AppendShip)(walk_base+0x297a40))(vec,&ship);
        }
    }
}

static inline int substep_ship_gate(Byte *ship) {
    ObjectGate test=(ObjectGate)ptr(ptr(ship+0x20)+0x70);
    if ((Byte *)test!=walk_base+0xdc9b50) return test(ship+0x20);
    if (i64(ship+0xb00)<=0) return 0;
    ObjectGate leaf=(ObjectGate)ptr(ptr(ship+0x40)+0x308);
    return (Byte *)leaf==walk_base+0xdd1bc0 ? !(ship[0x510]&8) : !leaf(ship+0x40);
}

static __attribute__((noinline)) void busy_pass150(Byte *world,int32_t count,int32_t first) {
    for (int32_t i=first;i<count;i++) {
        /* Re-read the current vector after every callback. Only hint the
           cache; do not read future object fields or retain any pointer. */
        if (count-i>9 && count==i32(walk_base+0x2a3580c) &&
            count<=i32(walk_base+0x2a35808)) {
            uintptr_t hint=(uintptr_t)((Byte **)ptr(walk_base+0x2a35800))[i+9];
            if (hint) {
                __builtin_prefetch((const void *)(hint+0x20u),0,3);
                __builtin_prefetch((const void *)(hint+0xa58u),0,3);
                __builtin_prefetch((const void *)(hint+0xb00u),0,3);
                __builtin_prefetch((const void *)(hint+0x510u),0,3);
            }
        }
        Byte *ship=((Byte **)ptr(walk_base+0x2a35800))[i];
        Byte *fleet=world_resolve((uint32_t)i32(ship+0xa58),ptr(walk_base+0x3357ba0),
                                 (Byte *const *)(walk_base+0x3358130),0x30);
        ObjectGate valid=(ObjectGate)ptr(ptr(fleet+0x18)+0x20);
        if (((Byte *)valid==walk_base+0x1c9600 || valid(fleet+0x18)) && substep_ship_gate(ship)) {
            if (!(i32(ship+0x510)&0x120)) fleet_ship_visit(ship);
            int32_t timer=i32(ship+0xb1c);
            if (timer>0) *(int32_t *)(ship+0xb1c)=timer-1;
            uint32_t *flags=(uint32_t *)(ship+0x510);
            if (*flags&4) *flags&=~4u;
        }
        if (i%1000==0 && ((PollWorld)(walk_base+0x2e8390))(world,0))
            ((void (*)(void))(walk_base+0x2e8420))();
    }
}

API void world_ship_pass(Byte *world,int32_t count) {
    /* Sample work actually performed, not future objects. Stay with the
       original visitor on busy prefixes. Decisions last only for this pass. */
    unsigned expensive=0;
    for (int32_t i=0;i<count && i<64;i++) {
        /* Re-read the current vector after every callback. Only hint the
           cache; do not read future object fields or retain any pointer. */
        if (count-i>9 && count==i32(walk_base+0x2a3580c) &&
            count<=i32(walk_base+0x2a35808)) {
            uintptr_t hint=(uintptr_t)((Byte **)ptr(walk_base+0x2a35800))[i+9];
            if (hint) {
                __builtin_prefetch((const void *)(hint+0x20u),0,3);
                __builtin_prefetch((const void *)(hint+0xa58u),0,3);
                __builtin_prefetch((const void *)(hint+0xb00u),0,3);
                __builtin_prefetch((const void *)(hint+0x510u),0,3);
            }
        }
        Byte *ship=((Byte **)ptr(walk_base+0x2a35800))[i];
        Byte *fleet=world_resolve((uint32_t)i32(ship+0xa58),ptr(walk_base+0x3357ba0),
                                 (Byte *const *)(walk_base+0x3358130),0x30);
        ObjectGate valid=(ObjectGate)ptr(ptr(fleet+0x18)+0x20);
        if (((Byte *)valid==walk_base+0x1c9600 || valid(fleet+0x18)) && substep_ship_gate(ship)) {
            if (!(i32(ship+0x510)&0x120)) expensive+=visit_current150(ship);
            int32_t timer=i32(ship+0xb1c);
            if (timer>0) *(int32_t *)(ship+0xb1c)=timer-1;
            uint32_t *flags=(uint32_t *)(ship+0x510);
            if (*flags&4) *flags&=~4u;
        }
        if (i%1000==0 && ((PollWorld)(walk_base+0x2e8390))(world,0))
            ((void (*)(void))(walk_base+0x2e8420))();
    }
    if (count<=64) return;
    if (expensive>48) {
        busy_pass150(world,count,64);
        return;
    }
    for (int32_t i=64;i<count;i++) {
        /* Re-read the current vector after every callback. Only hint the
           cache; do not read future object fields or retain any pointer. */
        if (count-i>9 && count==i32(walk_base+0x2a3580c) &&
            count<=i32(walk_base+0x2a35808)) {
            uintptr_t hint=(uintptr_t)((Byte **)ptr(walk_base+0x2a35800))[i+9];
            if (hint) {
                __builtin_prefetch((const void *)(hint+0x20u),0,3);
                __builtin_prefetch((const void *)(hint+0xa58u),0,3);
                __builtin_prefetch((const void *)(hint+0xb00u),0,3);
                __builtin_prefetch((const void *)(hint+0x510u),0,3);
            }
        }
        Byte *ship=((Byte **)ptr(walk_base+0x2a35800))[i];
        Byte *fleet=world_resolve((uint32_t)i32(ship+0xa58),ptr(walk_base+0x3357ba0),
                                 (Byte *const *)(walk_base+0x3358130),0x30);
        ObjectGate valid=(ObjectGate)ptr(ptr(fleet+0x18)+0x20);
        if (((Byte *)valid==walk_base+0x1c9600 || valid(fleet+0x18)) && substep_ship_gate(ship)) {
            if (!(i32(ship+0x510)&0x120)) visit_current150(ship);
            int32_t timer=i32(ship+0xb1c);
            if (timer>0) *(int32_t *)(ship+0xb1c)=timer-1;
            uint32_t *flags=(uint32_t *)(ship+0x510);
            if (*flags&4) *flags&=~4u;
        }
        if (i%1000==0 && ((PollWorld)(walk_base+0x2e8390))(world,0))
            ((void (*)(void))(walk_base+0x2e8420))();
    }
}

static inline Byte *frame_type(unsigned i) {
    return walk_base+(i<5 ? 0x24e8370 : i==5 ? 0x2537f10 : 0x2537ef0);
}

API Byte *world_record_move(Byte *dest,Byte *source) {
    if (!separate(dest,source,176)) return ((MoveFrame)(walk_base+0x34f7a0))(dest,source);
    for (unsigned i=4;i<7;i++) {
        if (ptr(frame_type(i)+16)!=walk_base+0x16b5d0) return ((MoveFrame)(walk_base+0x34f7a0))(dest,source);
    }
    for (unsigned i=0;i<7;i++) {
        if (ptr(source+24*i)!=frame_type(i)) return ((MoveFrame)(walk_base+0x34f7a0))(dest,source);
    }
    for (unsigned i=0;i<7;i++) {
        Byte *to=dest+24*i,*from=source+24*i;
        *(Byte **)to=frame_type(i);
        _mm_storeu_si128((__m128i *)(to+8),_mm_loadu_si128((const __m128i *)(from+8)));
        _mm_storeu_si128((__m128i *)(from+8),_mm_setzero_si128());
    }
    *(uint16_t *)(dest+168)=*(const uint16_t *)(source+168);
    return dest;
}

API void world_record_clear(void) {
    int32_t *used=(int32_t *)(walk_base+0x3747150);
    if (*used<=0) return;
    Byte *row=ptr(walk_base+0x3747148);
    for (int32_t remaining=*used;remaining>0;row+=192) {
        if (!row[4]) continue;
        Byte *frame=row+16;
        uintptr_t allocations=0;
        for (unsigned i=0;i<7;i++) allocations|=(uintptr_t)ptr(frame+24*i+8);
        if (allocations) ((void (*)(Byte *))(walk_base+0x2ef350))(frame);
        else for (unsigned i=0;i<7;i++) {
            *(Byte **)(frame+i*24)=frame_type(i);
            *(int32_t *)(frame+i*24+20)=0;
        }
        row[4]=0;
        remaining=*used-1;
        *used=remaining;
    }
}

/* Ship daily admission. All inputs are read at the original daily call site.
   No retained object list, result cache, thread, cadence change or diagnostics. */
static Byte *sm97_base;
static uint32_t sm97_u32(const Byte *p) { return *(const uint32_t *)p; }
static Byte *sm97_object(uint32_t global, uint32_t id, unsigned id_offset) {
    Byte *r=ptr(sm97_base+global);
    if (!r || (id&0xffffffu)>=sm97_u32(r+0x20)) return 0;
    Byte *p=ptr(ptr(r+0x18)+(uintptr_t)(id&0xffffffu)*16+8);
    return p && sm97_u32(p+id_offset)==id ? p : 0;
}
static int sm97_method(const Byte *p, unsigned slot, uint32_t expected) {
    return p && ptr(p) && ptr(ptr(p)+slot)==sm97_base+expected;
}
static int sm97_no_delta(int64_t value, int64_t limit, int64_t rate) {
    return rate==0 || limit==0 || (rate>0 ? value>=limit : value<=SCALE);
}
static int sm97_effective_limit(int64_t maximum, int64_t factor, int64_t *out) {
    /* Same exact signed multiply/divide fast range as the engine. Unusual
       negative or overflow-range inputs retain its full numeric path. */
    if ((uint64_t)maximum>UINT64_C(3037000499) ||
        (uint64_t)factor>UINT64_C(3037000499)) return 0;
    *out=maximum*factor/SCALE;
    return 1;
}
static int sm97_repair_idle(Byte *ship) {
    if (sm97_u32(ship+0x510)&0x120u) return 0;
    if (!sm97_method(ship+0x40,0x90,0x1cadc0) ||
        !sm97_method(ship+0x518,0x10,0x2a0370)) return 0;
    Byte *fleet=sm97_object(0x3357ba0,sm97_u32(ship+0xa58),0x30);
    if (!fleet) return 0;
    unsigned kind=fleet[0x1280];
    if (kind==5 || kind==6 || kind==9) {
        Byte *country=sm97_object(0x335a1e8,sm97_u32(fleet+0x448),0x20);
        /* Invalid-owner decay is mandatory, even when the hull is full. */
        if (!country || !sm97_method(country+0x18,8,0x1c9600)) return 0;
    }
    Byte *system=sm97_object(0x335a398,sm97_u32(fleet+0x5a8),8);
    if (!system || !sm97_method(system,8,0x1c9600)) return 0;
    int32_t stamp=i32(ship+0xd98);
    if (stamp) {
        Byte *world=ptr(sm97_base+0x3359b98);
        if (!world) return 0;
        /* The two native calendar helpers sum to this truncated quotient.
           All subtraction/addition is deliberately modulo 2^32. */
        int32_t day=(int32_t)((uint32_t)stamp-43800000u)/24;
        uint32_t delay=sm97_u32(sm97_base+(ship[0x980]==10 ? 0x335ab10 : 0x335ab08));
        if ((int32_t)((uint32_t)day-sm97_u32(world+0xc4)+delay)<=0) return 0;
    }
    if (!sm97_no_delta(i64(ship+0xb00),i64(ship+0xfb8),i64(ship+0x1028))) return 0;
    int64_t limit;
    if (i64(ship+0x1030)!=0) {
        if (!sm97_effective_limit(i64(ship+0xfc8),i64(ship+0xfd8),&limit) ||
            !sm97_no_delta(i64(ship+0xb10),limit,i64(ship+0x1030))) return 0;
    }
    if (i64(ship+0xb08)<i64(ship+0xfc0) && i32(ship+0xb1c)<1 && i64(ship+0x1038)!=0) {
        if (!sm97_effective_limit(i64(ship+0xfc0),i64(ship+0xfd0),&limit) ||
            !sm97_no_delta(i64(ship+0xb08),limit,i64(ship+0x1038))) return 0;
    }
    return 1;
}
API unsigned ship97_configure(Byte *base) {
    if (!base || (sm97_base && sm97_base!=base)) return 0;
    sm97_base=base;return 1;
}
API void ship97_effects(Byte *ship) {
    if (i32(ship+0xde4)>0) ((void (*)(Byte *))(sm97_base+0xdb8ba0))(ship);
}
API void ship97_service(Byte *ship) {
    if (sm97_repair_idle(ship)) {
        /* Native no-progress epilogue clears the 'repairing' flag. */
        *(uint32_t *)(ship+0x510)&=~1u;
    } else ((void (*)(Byte *))(sm97_base+0xdbacb0))(ship);
    /* Re-read after each callback: earlier tasks may alter later admission. */
    if (sm97_u32(ship+0x510)&16u) ((void (*)(Byte *))(sm97_base+0xdbbd20))(ship);
    ((void (*)(Byte *))(sm97_base+0xdb8ec0))(ship);
    if (i64(ship+0xb30)>=0) ((void (*)(Byte *))(sm97_base+0xdcaf30))(ship);
}

/* Coherent fleet statistics: one current validation walk, retained contributions.
   No time-based staleness. Native motion, orders and combat stay independent. */
#define FS_ROWS 32768u
#define FS_MAX_SHIPS 4096u
#define FS_BUDGET (64u*1024u*1024u)
typedef struct {
    uint32_t id, special;
    int64_t power, modifier, country, adjusted;
} FsInput;
typedef struct {
    _Atomic unsigned busy;
    uint32_t id, usable;
    uint16_t capacity, count;
    const Byte *fleet, *world, *ships;
    FsInput *inputs;
    uint64_t power, adjusted;
} FsRow;
/* Each worker owns a complete private cache line, including the lease. */
_Static_assert(FS_MAX_SHIPS<=UINT16_MAX && sizeof(FsRow)==64,"fleet row contract");
static _Alignas(64) FsRow fs_rows[FS_ROWS];
static _Atomic uint64_t fs_bytes;
static struct {
    Byte *base;
    void *heap;
    void *(*alloc)(void *,uint32_t,uintptr_t);
    int (*free)(void *,uint32_t,void *);
} fs_api;

API unsigned fleet100_configure(void *const *args,unsigned count) {
    if (!args || count!=4) return 0;
    for (unsigned i=0;i<count;i++) if (!args[i]) return 0;
    if (fs_api.base) return fs_api.base==args[0] && fs_api.heap==args[1] &&
        (void *)fs_api.alloc==args[2] && (void *)fs_api.free==args[3];
    fs_api.base=args[0];fs_api.heap=args[1];
    fs_api.alloc=(void *(*)(void *,uint32_t,uintptr_t))args[2];
    fs_api.free=(int (*)(void *,uint32_t,void *))args[3];
    return 1;
}
static Byte *fs_resolve(uint32_t db,uint32_t fallback,uint32_t id,unsigned offset) {
    return world_resolve(id,ptr(fs_api.base+db),(Byte *const *)(fs_api.base+fallback),offset);
}
static int fs_method(Byte *object,unsigned offset,uint32_t rva) {
    return object && ptr(object) && ptr(ptr(object)+offset)==fs_api.base+rva;
}
static int fs_false(Byte *object,unsigned offset) {
    if (!object || !ptr(object)) return 0;
    Byte *fn=ptr(ptr(object)+offset);
    uintptr_t rva=(uintptr_t)fn-(uintptr_t)fs_api.base;
    return rva>=0x1000 && rva<0x2000000 &&
        (fn[0]==0x30 || fn[0]==0x32 || fn[0]==0x31 || fn[0]==0x33) && fn[1]==0xc0 && fn[2]==0xc3;
}
static Byte *fs_stage(Byte *ship) {
    if (!fs_method(ship+0x518,0x10,0x2a0370)) return 0;
    Byte *design=fs_resolve(0x3359b10,0x3359b08,(uint32_t)i32(ship+0xa48),0x10);
    if (!design || !ptr(design+0x20)) return 0;
    int32_t stage=i32(ship+0xa44);
    if (stage<0 || stage>=i32(design+0x2c)) stage=0;
    return ptr(design+0x20)+(uintptr_t)(uint32_t)stage*0x110;
}
static int fs_modifier(Byte *table,unsigned key,int64_t *out) {
    int32_t count=i32(table+0x1c);
    *out=0;
    if (count<=0) return 1;
    if (count>1048576 || !ptr(table+0x10) || !ptr(table+0x38)) return 0;
/* Each lane tests four consecutive modifier IDs. Keep the first match,
     * even if the same ID occurs several times. No read past the final ID. */
    const Byte *keys=ptr(table+0x10);
    int32_t i=0;
    if(count>=4){
        __m128i query=_mm_set1_epi32((int)key);
        for(;i+8<=count;i+=8){
            const __m128i *p=(const __m128i *)(keys+(uintptr_t)i*4);
            __m128i x=_mm_cmpeq_epi32(_mm_loadu_si128(p),query);
            __m128i y=_mm_cmpeq_epi32(_mm_loadu_si128(p+1),query);
            unsigned matches=(unsigned)_mm_movemask_epi8(_mm_packs_epi32(x,y));
            if(matches){i+=(int32_t)(__builtin_ctz(matches)>>1);goto found171;}
        }
        if(i+4<=count){
            __m128i x=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(keys+(uintptr_t)i*4)),query);
            unsigned matches=(unsigned)_mm_movemask_epi8(x);
            if(matches){i+=(int32_t)(__builtin_ctz(matches)>>2);goto found171;}
            i+=4;
        }
    }
    if(i<count&&(uint32_t)i32(keys+(uintptr_t)i*4)==key)goto found171;
    ++i;
    if(i<count&&(uint32_t)i32(keys+(uintptr_t)i*4)==key)goto found171;
    ++i;
    if(i>=count||(uint32_t)i32(keys+(uintptr_t)i*4)!=key)return 1;
found171:
    {

        Byte *meta=ptr(fs_api.base+0x2a42d50);
        if (!meta) return 0;
        int64_t v=i64(ptr(table+0x38)+(uintptr_t)i*16);
        if (i32(meta+(uintptr_t)key*0xb0+0xa8)&32) {
            if (v<0) v=0;
            if (v>SCALE) v=SCALE;
        }
        *out=v;return 1; /* The first duplicate, exactly as in the engine. */
    }
    return 1;
}
static int fs_input(Byte *ship,uint32_t id,int64_t country,FsInput *out) {
    Byte *stage=fs_stage(ship);
    if (!stage || !ptr(stage+8) || !fs_method(ship+0x40,0x90,0x1cadc0)) return 0;
    int64_t power;
    if (stage[0x108]&1) power=i64(stage+0x68);
    else {
        Byte *army=fs_resolve(0x335a1d8,0x3358ba0,(uint32_t)i32(ship+0xb28),0x10);
        /* Army-backed strength has extra dependencies; retain its native path. */
        if (!army || !fs_false(army+8,8)) return 0;
        power=0;
        if (!(i32(ship+0x510)&0x120) && i64(ship+0x5e8)>0) {
            power=i64(ship+0x1018);
            if (power<0x8000) power=0x8000;
        }
    }
    int64_t modifier;
    if (!fs_modifier(ship+0xb88,0x241,&modifier)) return 0;
    out->id=id;out->power=power;out->modifier=modifier;
    out->special=((uint32_t)i32(ptr(stage+8)+0x100)>>14)&1;
    out->country=out->special?country:0;
    return 1;
}
/* Signed division truncates toward zero; shifts/multiplication explicitly wrap.
   This also covers the engine's extreme modded fixed-point values. */
static uint64_t fs_factor(int64_t value) {
    int64_t remainder=value%SCALE;
    return (uint64_t)((remainder*INT64_C(0x40000000))/INT64_C(0xc3500000))+
        ((uint64_t)(value/SCALE)<<15);
}
static int64_t fs_adjusted(const FsInput *in) {
    int64_t offset=(int64_t)((uint64_t)in->modifier+(uint64_t)SCALE);
    if(!in->modifier&&!in->country)
        return (int64_t)((uint64_t)in->power<<15)>>15;
    uint64_t factor=fs_factor(offset)+(in->country?fs_factor(in->country):0);
    return (int64_t)(factor*(uint64_t)in->power)>>15;
}
static int fs_equal(const FsInput *a,const FsInput *b) {
    return a->id==b->id && a->special==b->special && a->power==b->power &&
        a->modifier==b->modifier && a->country==b->country;
}
static int fs_room(FsRow *row,unsigned count) {
    if (row->capacity>=count) return 1;
    unsigned capacity=4;while(capacity<count) capacity*=2;
    uint64_t size=(uint64_t)capacity*sizeof(FsInput);
    uint64_t was=atomic_fetch_add_explicit(&fs_bytes,size,memory_order_relaxed);
    if (was>FS_BUDGET || size>FS_BUDGET-was) {
        atomic_fetch_sub_explicit(&fs_bytes,size,memory_order_relaxed);return 0;
    }
    FsInput *next=fs_api.alloc(fs_api.heap,0,(uintptr_t)size);
    if (!next) {atomic_fetch_sub_explicit(&fs_bytes,size,memory_order_relaxed);return 0;}
    if (row->inputs) {
        if (!fs_api.free(fs_api.heap,0,row->inputs)) {
            /* A foreign allocator failure must not lose either owning block. */
            fs_api.free(fs_api.heap,0,next);
            atomic_fetch_sub_explicit(&fs_bytes,size,memory_order_relaxed);return 0;
        }
        atomic_fetch_sub_explicit(&fs_bytes,(uint64_t)row->capacity*sizeof(FsInput),memory_order_relaxed);
    }
    row->inputs=next;row->capacity=capacity;row->usable=0;return 1;
}
static int fs_summary(Byte *fleet,uint64_t *power,uint64_t *adjusted) {
    unsigned flags=(uint32_t)i32(fleet+0x1268);
    if ((flags&2) && (fleet[0x1280]!=10 || !(flags&512))) {
        *power=*adjusted=0;return 1;
    }
    int32_t count=i32(fleet+0x32c);
    if ((uint32_t)count>FS_MAX_SHIPS) return 0;
    if (!count) {*power=*adjusted=0;return 1;}
    Byte *ids=ptr(fleet+0x320),*world=ptr(fs_api.base+0x3359b98);
    Byte *ships=ptr(fs_api.base+0x335a1c8);
    if (!ids || !world || !ships) return 0;
    uint32_t id=(uint32_t)i32(fleet+0x30);
    FsRow *row=&fs_rows[id&(FS_ROWS-1)];
    unsigned unlocked=0;
    if (!atomic_compare_exchange_strong_explicit(&row->busy,&unlocked,1,memory_order_acquire,memory_order_relaxed)) return 0;
    int ok=0;
    /* Singletons use the same validated inputs, lease, and final guards.
       No per-ship heap reservation, stale publication or cross-visit state. */
    if(count==1){
        row->usable=0;
        Byte *country=fs_resolve(0x335a1e8,0x3358118,(uint32_t)i32(fleet+0x448),0x20);
        if(!country)goto done;
        Byte *table=country+0x3670;
        int32_t types=i32(table+0x1c);
        if(types>1048576||(types>0&&(!ptr(table+0x10)||!ptr(table+0x38))))goto done;
        uint32_t sid=(uint32_t)i32(ids);
        Byte *ship=world_resolve(sid,ships,(Byte *const *)(fs_api.base+0x33587a8),0x18);
        FsInput current;
        if(!ship||!fs_input(ship,sid,0,&current))goto done;
        /* fs_input uses country only on special designs. Retain the original
           metadata fallback even on a missing definition table. */
        if(current.special||(types>0&&!ptr(fs_api.base+0x2a42d50))){
            int64_t mod;
            if(!fs_modifier(table,0x216,&mod))goto done;
            if(current.special)current.country=mod;
        }
        if(ptr(fleet+0x320)!=ids||i32(fleet+0x32c)!=1||
           ptr(fs_api.base+0x3359b98)!=world||ptr(fs_api.base+0x335a1c8)!=ships)goto done;
        *power=(uint64_t)current.power;*adjusted=(uint64_t)fs_adjusted(&current);
        ok=1;goto done;
    }
    if (!fs_room(row,(unsigned)count)) goto done;
    unsigned same=row->usable && row->id==id && row->fleet==fleet && row->world==world && row->ships==ships && row->count==(unsigned)count;
    uint64_t p=same?row->power:0,a=same?row->adjusted:0;
    row->usable=0;
    Byte *country=fs_resolve(0x335a1e8,0x3358118,(uint32_t)i32(fleet+0x448),0x20);
    int64_t country_mod;
    if (!country || !fs_modifier(country+0x3670,0x216,&country_mod)) goto done;
    for (unsigned i=0;i<(unsigned)count;i++) {
        uint32_t sid=(uint32_t)i32(ids+(uintptr_t)i*4);
        Byte *ship=world_resolve(sid,ships,(Byte *const *)(fs_api.base+0x33587a8),0x18);
        FsInput current;
        if (!ship || !fs_input(ship,sid,country_mod,&current)) goto done;
        FsInput *previous=&row->inputs[i];
        if (same && fs_equal(previous,&current)) continue;
        current.adjusted=fs_adjusted(&current);
        if (same) {p-=(uint64_t)previous->power;a-=(uint64_t)previous->adjusted;}
        p+=(uint64_t)current.power;a+=(uint64_t)current.adjusted;
        *previous=current;
    }
    if (ptr(fleet+0x320)!=ids || i32(fleet+0x32c)!=count || ptr(fs_api.base+0x3359b98)!=world || ptr(fs_api.base+0x335a1c8)!=ships) goto done;
    row->id=id;row->fleet=fleet;row->world=world;row->ships=ships;row->count=(unsigned)count;
    row->power=p;row->adjusted=a;row->usable=1;
    *power=p;*adjusted=a;ok=1;
done:
    atomic_store_explicit(&row->busy,0,memory_order_release);
    return ok;
}
API void fleet100_statistics(Byte *fleet) {
    uint64_t power,adjusted;
    if (fs_summary(fleet,&power,&adjusted)) {
        *(uint64_t *)(fleet+0x308)=power;*(uint64_t *)(fleet+0x310)=adjusted;
    } else {
        int64_t out;
        ((void *(*)(Byte *,int64_t *,int,unsigned char))(fs_api.base+0xd9d8a0))(fleet,&out,1,1);
        *(int64_t *)(fleet+0x308)=out;
        ((void *(*)(Byte *,int64_t *))(fs_api.base+0xd9db80))(fleet,&out);
        *(int64_t *)(fleet+0x310)=out;
    }
}
API unsigned char fleet100_stage_flag(Byte *fleet) {
    int32_t n=i32(fleet+0x32c);
    if (n<0 || (uint32_t)n>FS_MAX_SHIPS) goto original;
    Byte *ids=ptr(fleet+0x320);
    if (n && !ids) goto original;
    for (int32_t i=0;i<n;i++) {
        Byte *ship=fs_resolve(0x335a1c8,0x33587a8,(uint32_t)i32(ids+(uintptr_t)i*4),0x18);
        if (!ship) goto original;
        Byte *stage=fs_stage(ship);
        if (!stage || !ptr(stage+8)) goto original;
        if ((uint32_t)i32(ptr(stage+8)+0x100)&(1u<<20)) return 1;
    }
    return 0;
original:
    return ((unsigned char (*)(Byte *))(fs_api.base+0xd97fd0))(fleet);
}
API void fleet100_monthly(Byte *fleet) {
    Byte *definition=ptr(fleet+0x488);
    if (definition && fs_false(definition,8)) return;
    if (definition && fs_method(definition,8,0x1c9600)) {
        if (i64(definition+0x3d0)<=0) return;
        Byte *world=ptr(fs_api.base+0x3359b98);
        if (world) {
            int32_t day=(int32_t)((uint32_t)i32(world+0xc0)-43800000u)/24;
            int32_t in_year=day%360;if(in_year<0)in_year+=360;
            if (in_year%30!=1) return;
        }
    }
    ((void (*)(Byte *))(fs_api.base+0xd82a30))(fleet);
}

/* Fleet contact geometry: resolve once per entry, never retain an object. */
static Byte *fc116_resolve(Byte *registry,Byte *fallback,uint32_t id,unsigned idoff) {
    uint32_t slot=id&0xffffffu;
    if(slot<(uint32_t)i32(registry+0x20)) {
        Byte *object=ptr(ptr(registry+0x18)+(uintptr_t)slot*16+8);
        if(object && (uint32_t)i32(object+idoff)==id) return object;
    }
    return fallback;
}
static Byte *fc116_position(Byte *fleet) {
    Byte *receiver=fleet+0x38;
    return ((Byte *(*)(Byte *))ptr(ptr(receiver)+8))(receiver);
}
API void fleet116_contact(Byte *context) {
    Byte *base=walk_base;
    uint64_t sum[2]={(uint64_t)i64(context+0x50),(uint64_t)i64(context+0x58)},output[8];
    int32_t count=i32(context+0x1c);
    unsigned seen=0;
    if(count>0) {
        Byte *fr=ptr(base+0x3357ba0),*ff=ptr(base+0x3358130);
        Byte *sr=ptr(base+0x335a1c8),*sf=ptr(base+0x33587a8);
        for(int64_t n=0;n<count;++n) {
            Byte *fleet=ff;
            /* A missing registry must not read the corresponding ID array. */
            if(fr) fleet=fc116_resolve(fr,ff,(uint32_t)i32(ptr(context+0x10)+(uintptr_t)n*16+8),0x30);
            uint32_t flags=(uint32_t)i32(fleet+0x1268);
            if((flags&4u) && i32(fleet+0x32c)!=0) {if(seen) continue;seen=1;}
            unsigned found=0;
            if(!(flags&2u) && i32(fleet+0x32c)!=0) {
                Byte *ship=sf;
                if(sr) ship=fc116_resolve(sr,sf,(uint32_t)i32(ptr(fleet+0x320)),0x18);
                if(i64(ship+0x608)>0) {
                    Byte *self=ptr(context+0x78),*entry=ptr(fleet+0x7a8);
                    uint32_t selfid=self?(uint32_t)i32(self+0x30):UINT32_MAX;
                    Byte *end=entry+(int64_t)i32(fleet+0x7b4)*16;
                    for(;entry!=end;entry+=16) if((uint32_t)i32(entry+8)==selfid) {found=1;break;}
                }
            }
            if(found) {sum[0]+=(uint64_t)i64(fleet+0x7e8);sum[1]+=(uint64_t)i64(fleet+0x7f0);}
            else {
                Byte *position=fc116_position(fleet);
                sum[0]+=(uint64_t)i64(position+8);sum[1]+=(uint64_t)i64(position+0x10);
                // Unknown virtual getters can change later objects or registries.
                fr=ptr(base+0x3357ba0);ff=ptr(base+0x3358130);
                sr=ptr(base+0x335a1c8);sf=ptr(base+0x33587a8);
            }
        }
        count=i32(context+0x1c);
    }
    /* The game first multiplies by SCALE, then divides by (count+1)*SCALE
     * only inside this signed interval. Outside, it has several distinct
     * rounding paths. Do not simplify those. Count was refreshed after calls. */
    const uint64_t limit=INT64_MAX/SCALE;
    uint64_t *result=output;
    if((uint32_t)count<INT32_MAX && sum[0]+limit<=2*limit && sum[1]+limit<=2*limit) {
        if(!count) {
            output[0]=sum[0];output[1]=sum[1];
        } else if(count==1) {
            output[0]=(uint64_t)((int64_t)sum[0]/2);
            output[1]=(uint64_t)((int64_t)sum[1]/2);
        } else {
            int64_t n=(int64_t)count+1;
            output[0]=(uint64_t)((int64_t)sum[0]/n);
            output[1]=(uint64_t)((int64_t)sum[1]/n);
        }
    } else {
        int64_t divisor=(int64_t)(int32_t)((uint32_t)count+1u)*100000;
        result=((uint64_t *(*)(uint64_t *,uint64_t *,int64_t *))(base+0x3aa710))(sum,output,&divisor);
    }
    Byte *position=fc116_position(ptr(context+0x78));
    Byte *registry=ptr(base+0x335a398),*system;
    if(registry) system=fc116_resolve(registry,ptr(base+0x3359b80),(uint32_t)i32(position+0x20),8);
    else system=ptr(base+0x3359b80);
    *(uint64_t *)(context+0x50)=result[0];*(uint64_t *)(context+0x58)=result[1];
    *(uint64_t *)(context+0x60)=0;*(uint32_t *)(context+0x68)=system?(uint32_t)i32(system+8):UINT32_MAX;
    *(uint16_t *)(context+0x6c)=0;
}

/* MyLitleOPT 150 lab. Zero-result proof for a single contact-preparation
 * call. No retained answers, no publication to other workers, no timers.
 * The two callers have already resolved the fleet and its embedded context.
 * Nothing is written and no callback is invoked before a possible bailout. */
typedef void (*Prepare150Original)(Byte *);
static inline Byte *fp150_get(Byte *registry,uint32_t id,unsigned idoff) {
    if(!registry||id==UINT32_MAX)return 0;
    uint32_t slot=id&0xffffffu;
    if(slot>=(uint32_t)i32(registry+0x20))return 0;
    Byte *data=ptr(registry+0x18);
    if(!data)return 0;
    Byte *object=ptr(data+(uintptr_t)slot*16+8);
    return object&&(uint32_t)i32(object+idoff)==id?object:0;
}
static inline int fp150_empty(Byte *context,Byte *base) {
    Byte *source=ptr(context+0x78);
    if(!source||source+0x798!=context)return 0;
    uint32_t state=(uint32_t)i32(source+0x690);
    if(state!=2&&state!=3)return 0;
    uint32_t flags=(uint32_t)i32(source+0x1268);
    if(!(flags&1024u)||(flags&(1u<<21)))return 0;
    int32_t ships=i32(source+0x32c);
    if(ships<0||(ships&&i32(source+0x134c)>0))return 0;
    if(source[0x1280]==12||!ptr(source+0x2c8))return 0;
    /* Both special modes can reach work even for equal owners. */
    if(base[0x2a431a0]||i32(source+0x1310)==2)return 0;
    Byte *gate=base+0x25c4290,*pos=base+0x25c42c8;
    if(ptr(source+0x18)!=gate||ptr(source+0x38)!=pos||
       ptr(gate+0x20)!=base+0x1c9600||ptr(pos+8)!=base+0xd9acd0)return 0;
    Byte *fleets=ptr(base+0x3357ba0);
    uint32_t sid=(uint32_t)i32(source+0x30);
    if(fp150_get(fleets,sid,0x30)!=source||source==ptr(base+0x3358130))return 0;
    uint32_t oid=(uint32_t)i32(source+0x448);
    Byte *country=fp150_get(ptr(base+0x335a1e8),oid,0x20);
    if(!country||country==ptr(base+0x3358118))return 0;
    /* d91960 reads the country and may call its validation method. Refuse
     * anything except the constant true leaf on that path. */
    if((flags&2048u)&&source[0x1280]!=10) {
        Byte *v=ptr(country+0x18);
        if(!v||ptr(v+8)!=base+0x1c9600||!ptr(country+0x2f28))return 0;
    }
    /* d9acd0 returns (fleet+0x38)+0x550. 3e1d40 resolves the full ID. */
    uint32_t sysid=(uint32_t)i32(source+0x5a8);
    Byte *sys=fp150_get(ptr(base+0x335a398),sysid,8);
    if(!sys||sys==ptr(base+0x3359b80))return 0;
    uint32_t n=(uint32_t)i32(sys+0x1274);
    Byte *ids=ptr(sys+0x1268);
    if(!n||n>256||!ids||i32(sys+0x1270)<(int32_t)n)return 0;
    Byte *data=ptr(fleets+0x18);
    uint32_t cap=(uint32_t)i32(fleets+0x20);
    if(!data||cap>0x1000000u)return 0;
    for(uint32_t j=0;j<n;j++){
        uint32_t id=(uint32_t)i32(ids+4*j),slot=id&0xffffffu;
        if(slot>=cap||id==UINT32_MAX)return 0;
        Byte *t=ptr(data+(uintptr_t)slot*16+8);
        if(!t||(uint32_t)i32(t+0x30)!=id||ptr(t+0x18)!=gate||
            (uint32_t)i32(t+0x448)!=oid)return 0;
    }
    return 1;
}
API void fleet150_prepare(Byte *context) {
    Byte *base=walk_base;
    if(!fp150_empty(context,base)) {
        ((Prepare150Original)(base+0xe96010))(context);
        return;
    }
    *(uint32_t *)(context+0x154)=0;
    *(uint32_t *)(context+0x16c)=0;
    context[0x170]=0;
}
