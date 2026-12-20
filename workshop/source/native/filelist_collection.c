/* Own filename collector; the engine retains directory traversal and ownership. */
#include <stdint.h>
#include <stddef.h>

typedef int (*Visitor)(void *, const char *, const char *, int);
typedef int (*Enumerate)(const char *, Visitor, void *);
typedef void *(*Allocate)(uint64_t);
typedef void *(*Resize)(void *, uint64_t);
typedef void (*Release)(void *);
typedef int *(*ErrorSlot)(void);
typedef struct { Allocate allocate; Resize resize; Release release; } Allocator;
typedef struct { Enumerate enumerate; Allocator *allocator; ErrorSlot error_slot; } Bindings;
static Bindings bindings;
typedef struct { char *name; uint64_t hash; } Slot;
typedef struct {
    Allocator allocator;
    char **names;
    size_t count, capacity;
    Slot *slots;
    size_t slot_capacity;
    int error;
} Collection;

int native_entry(void *module, unsigned int reason, void *reserved) {
    (void)module; (void)reason; (void)reserved;
    return 1;
}

__declspec(dllexport) unsigned int configure(const Bindings *value) {
    if (!value || !value->enumerate || !value->allocator) return 0;
    bindings = *value;
    return 1;
}

static int *error_slot(void) {
    if (bindings.error_slot) return bindings.error_slot();
    void **tls;
    __asm__ volatile ("movq %%gs:0x58, %0" : "=r"(tls));
    return (int *)((char *)tls[0] + 0x350);
}

static int compare(const char *a, const char *b) {
    const unsigned char *x = (const unsigned char *)a;
    const unsigned char *y = (const unsigned char *)b;
    while (*x && *x == *y) { ++x; ++y; }
    return (*x > *y) - (*x < *y);
}

static size_t find_slot(const Slot *slots, size_t capacity, uint64_t hash, const char *name) {
    size_t i = (size_t)hash & (capacity - 1);
    while (slots[i].name && (slots[i].hash != hash || compare(slots[i].name, name)))
        i = (i + 1) & (capacity - 1);
    return i;
}

static int grow_slots(Collection *c) {
    size_t capacity = c->slot_capacity ? c->slot_capacity * 2 : 32;
    if (capacity < c->slot_capacity || capacity > SIZE_MAX / sizeof(Slot)) return 0;
    Slot *slots = c->allocator.allocate(capacity * sizeof(Slot));
    if (!slots) return 0;
    for (size_t i = 0; i < capacity; ++i) { slots[i].name = NULL; slots[i].hash = 0; }
    for (size_t i = 0; i < c->slot_capacity; ++i) if (c->slots[i].name) {
        Slot s = c->slots[i];
        slots[find_slot(slots, capacity, s.hash, s.name)] = s;
    }
    if (c->slots) c->allocator.release(c->slots);
    c->slots = slots;
    c->slot_capacity = capacity;
    return 1;
}

static int reserve_name(Collection *c) {
    if (c->count + 1 < c->capacity) return 1;
    size_t capacity = c->capacity < 16 ? 16 : c->capacity * 2;
    if (capacity < c->capacity || capacity > SIZE_MAX / sizeof(char *)) return 0;
    char **names = c->allocator.resize(c->names, capacity * sizeof(char *));
    if (!names) return 0;
    c->names = names;
    c->capacity = capacity;
    return 1;
}

/* Most physical folders arrive in nondecreasing byte order. Until the
 * first inversion deduplication only needs the last name. On inversion
 * bootstrap the ordinary hash table once from the unique sorted prefix. */
static uint64_t name_hash(const char *s){
    uint64_t h=UINT64_C(14695981039346656037);
    for(;*s;++s)h=(h^(unsigned char)*s)*UINT64_C(1099511628211);
    return h;
}
static int index_prefix(Collection *c){
    size_t cap=32;
    while(c->count>=cap/2){
        if(cap>SIZE_MAX/2)return 0;
        cap*=2;
    }
    if(cap>SIZE_MAX/sizeof(Slot))return 0;
    Slot *table=c->allocator.allocate(cap*sizeof(Slot));
    if(!table)return 0;
    for(size_t i=0;i<cap;++i)table[i].name=NULL;
    for(size_t i=0;i<c->count;++i){
        char *name=c->names[i];uint64_t h=name_hash(name);
        size_t slot=find_slot(table,cap,h,name);
        table[slot].name=name;table[slot].hash=h;
    }
    c->slots=table;c->slot_capacity=cap;return 1;
}
static int collect(void *context,const char *directory,const char *name,int type){
    (void)directory;(void)type;
    Collection *c=context;
    if(!c->slots&&c->count){
        int order=compare(c->names[c->count-1],name);
        if(!order)return 1;
        if(order>0&&!index_prefix(c))goto error;
    }
    size_t slot=0,length=0;
    uint64_t hash=UINT64_C(14695981039346656037);
    if(c->slots){
        while(name[length]){
            hash=(hash^(unsigned char)name[length])*UINT64_C(1099511628211);
            ++length;
        }
        slot=find_slot(c->slots,c->slot_capacity,hash,name);
        if(c->slots[slot].name)return 1;
        if(c->count>=c->slot_capacity/2){
            if(!grow_slots(c))goto error;
            slot=find_slot(c->slots,c->slot_capacity,hash,name);
        }
    }else while(name[length])++length;
    if(c->count>=UINT32_MAX-1||length==SIZE_MAX||!reserve_name(c))goto error;
    char *owned=c->allocator.allocate(length+1);
    if(!owned)goto error;
    for(size_t i=0;i<=length;i++)owned[i]=name[i];
    if(c->slots){c->slots[slot].hash=hash;c->slots[slot].name=owned;}
    c->names[c->count++]=owned;
    return 1;
error:
    c->error=2;return -1;
}

/* At successful enumeration both scratch regions are disjoint, aligned
 * and private. The table contains at least 2*n slots, each one holds an
 * address and a uint64_t. No hash or key survives past this point. */
static size_t run_end(char **a, size_t i, size_t n) {
    if (i + 1 == n) return n;
    size_t r = i + 2;
    if (compare(a[i], a[i + 1]) < 0) {
        while (r < n && compare(a[r - 1], a[r]) < 0) ++r;
    } else {
        /* The hash pass has already removed all duplicate names. */
        while (r < n && compare(a[r - 1], a[r]) > 0) ++r;
        size_t j = r - 1;
        while (i < j) {
            char *t = a[i];
            a[i++] = a[j];
            a[j--] = t;
        }
    }
    return r;
}

static void sort(Collection *c) {
    size_t n = c->count;
    if (n < 2 || !c->slots) return;
    char **a = c->names;
    char **b = (char **)(void *)c->slots;
    size_t *ends = (size_t *)(void *)(c->slots + n);
    size_t runs = 0;
    for (size_t i = 0; i < n; ) {
        i = run_end(a, i, n);
        ends[runs++] = i;
    }
    /* Store ends once. Rebuild only the smaller prefix on every level. */
    while (runs > 1) {
        size_t i = 0, pairs = 0;
        for (size_t k = 0; k < runs; k += 2) {
            size_t mid = ends[k], end = k + 1 < runs ? ends[k + 1] : mid;
            size_t j = mid, out = i;
            while (i < mid && j < end) {
                if (compare(a[i], a[j]) < 0) b[out++] = a[i++];
                else b[out++] = a[j++];
            }
            while (i < mid) b[out++] = a[i++];
            while (j < end) b[out++] = a[j++];
            ends[pairs++] = end;
            i = end;
        }
        char **swap = a;
        a = b;
        b = swap;
        runs = pairs;
    }
    if (a != c->names) {
        for (size_t i = 0; i < n; ++i) c->names[i] = a[i];
    }
}

__declspec(dllexport) char **enumerate_files(const char *directory) {
    Collection c = {0};
    c.allocator = *bindings.allocator;
    c.names = c.allocator.allocate(sizeof(char *));
    if (!c.names) { *error_slot() = 2; return NULL; }
    c.capacity = 1;
    int ok = bindings.enumerate(directory, collect, &c);
    int saved_error = *error_slot();
    if (ok) sort(&c);
    if (c.slots) c.allocator.release(c.slots);
    if (!ok) {
        for (size_t i = 0; i < c.count; ++i) c.allocator.release(c.names[i]);
        c.allocator.release(c.names);
        *error_slot() = saved_error == 29 && c.error ? c.error : saved_error;
        return NULL;
    }
    c.names[c.count] = NULL;
    return c.names;
}
