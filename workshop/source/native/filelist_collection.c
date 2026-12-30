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
    size_t replay,compact;
    int unsorted;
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

/* Most roots are already sorted. On a second mount handle an identical
 * sequence by comparing bytes with the first run. For general inputs defer
 * duplicates to a merge; each accepted name remains independently owned. */
static int sort(Collection *);
static int collect(void *context,const char *directory,const char *name,int type){
    (void)directory;(void)type;
    Collection *c=context;
    size_t n=c->count,length=0;
    if(c->unsorted && n>=4096 && n>=c->compact){
        if(!sort(c))goto error;
        n=c->count;c->unsorted=0;c->replay=0;c->compact=n*2;
    }
    if(n){
        if(c->replay && c->replay<n && !compare(c->names[c->replay],name)){
            c->replay++;return 1;
        }
        c->replay=0;
        if(!c->unsorted){
            const unsigned char *x=(const unsigned char *)c->names[n-1],*y=(const unsigned char *)name;
            while(y[length]&&x[length]==y[length])++length;
            if(x[length]==y[length])return 1;
            if(x[length]>y[length]){
                if(!compare(c->names[0],name)){c->replay=1;return 1;}
                c->unsorted=1;
            }
        }else if(name[0]==c->names[0][0]&&!compare(c->names[0],name)){
            c->replay=1;return 1;
        }
    }
    while(name[length])++length;
    if(n>=UINT32_MAX-1||length==SIZE_MAX||!reserve_name(c))goto error;
    char *owned=c->allocator.allocate(length+1);
    if(!owned)goto error;
    for(size_t i=0;i<=length;i++)owned[i]=name[i];
    c->names[n]=owned;c->count=n+1;
    return 1;
error:
    c->error=2;return -1;
}

static size_t run_end(char **a,size_t i,size_t n){
    if(i+1==n)return n;
    size_t r=i+2;
    if(compare(a[i],a[i+1])<=0){
        while(r<n&&compare(a[r-1],a[r])<=0)r++;
    }else{
        while(r<n&&compare(a[r-1],a[r])>0)r++;
        size_t j=r-1;
        while(i<j){char *t=a[i];a[i++]=a[j];a[j--]=t;}
    }
    return r;
}
static int sort(Collection *c){
    size_t n=c->count;
    if(n<2||!c->unsorted)return 1;
    /* One allocation before touching ownership, no failure after that.
     * Each merge pass writes a packed unique sequence, no post-sort scan. */
    char **scratch=c->allocator.allocate((n+((n+1)>>1))*sizeof(char *));
    if(!scratch)return 0;
    size_t *ends=(size_t *)(void *)(scratch+n),runs=0;
    char **a=c->names,**b=scratch;
    size_t out=0;
    for(size_t lo=0;lo<n;){
        size_t hi=run_end(a,lo,n);
        a[out++]=a[lo];
        for(size_t i=lo+1;i<hi;i++){
            if(!compare(a[out-1],a[i]))c->allocator.release(a[i]);
            else a[out++]=a[i];
        }
        ends[runs++]=out;lo=hi;
    }
    while(runs>1){
        size_t i=0,pairs=0;out=0;
        for(size_t k=0;k<runs;k+=2){
            size_t mid=ends[k],end=k+1<runs?ends[k+1]:mid;
            size_t j=mid;
            while(i<mid&&j<end){
                int d=compare(a[i],a[j]);
                if(d<0)b[out++]=a[i++];
                else if(d>0)b[out++]=a[j++];
                else{b[out++]=a[i++];c->allocator.release(a[j++]);}
            }
            while(i<mid)b[out++]=a[i++];
            while(j<end)b[out++]=a[j++];
            i=end;ends[pairs++]=out;
        }
        char **t=a;a=b;b=t;runs=pairs;
    }
    if(a!=c->names)for(size_t i=0;i<out;i++)c->names[i]=a[i];
    c->count=out;c->allocator.release(scratch);return 1;
}

__declspec(dllexport) char **enumerate_files(const char *directory) {
    Collection c = {0};
    c.allocator = *bindings.allocator;
    c.names = c.allocator.allocate(sizeof(char *));
    if (!c.names) { *error_slot() = 2; return NULL; }
    c.capacity = 1;
    int ok = bindings.enumerate(directory, collect, &c);
    int saved_error = *error_slot();
    if(ok&&!sort(&c)){ok=0;saved_error=2;}
    if (!ok) {
        for (size_t i = 0; i < c.count; ++i) c.allocator.release(c.names[i]);
        c.allocator.release(c.names);
        *error_slot() = saved_error == 29 && c.error ? c.error : saved_error;
        return NULL;
    }
    c.names[c.count] = NULL;
    return c.names;
}
