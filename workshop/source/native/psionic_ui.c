/* Own UI sprite-name builders. Inputs are read on every call; no status cache.
 * One owned output string, using the game's allocator and the caller's cleanup.
 */
#include <stdint.h>
#include <stddef.h>
typedef unsigned char Byte;
typedef void *(*Allocate)(size_t);
typedef void *(*Quadrant)(void *,void *,Byte,Byte,Byte,Byte);
typedef void *(*Neutral)(void *,void *,void *,Byte);
typedef void *(*Icon)(void *,void *,Byte);
typedef struct {
    uint32_t version,size;
    Allocate allocate;
    void **registry,**fallback;
    Quadrant original_quadrant;
    Neutral original_neutral;
    Icon original_icon;
} Bindings;
typedef struct {
    uint32_t mode,padding;
    void *allocator;
    union {char local[16];char *heap;} data;
    size_t length,capacity;
} String;
typedef struct {const char *text;size_t length;} Part;
#define PART(text) {text,sizeof(text)-1}
static Bindings binding;
static uint32_t configured;
int native_entry(void *module,unsigned int reason,void *reserved){
    (void)module;(void)reason;(void)reserved;return 1;
}
__declspec(dllexport) uint32_t configure(const Bindings *value){
    if(configured || !value || value->version!=1 || value->size!=sizeof(Bindings) ||
       !value->allocate || !value->registry || !value->fallback || !value->original_quadrant ||
       !value->original_neutral || !value->original_icon)return 0;
    binding=*value;configured=1;return 1;
}
static void *ptr(const void *p,size_t off){return *(void *const *)((const Byte *)p+off);}
static uint32_t id(const void *p,size_t off){return *(const uint32_t *)((const Byte *)p+off);}
static int64_t integer(const void *p,size_t off){return *(const int64_t *)((const Byte *)p+off);}
static Part definition_name(const void *definition){
    const String *name=(const String *)((const Byte *)definition+0x10);
    Part result={name->capacity>15?name->data.heap:name->data.local,name->length};return result;
}
static void *make(void *output,const Part *parts,size_t count){
    String *out=(String *)output;
    out->mode=0;out->padding=0;out->allocator=0;out->length=0;out->capacity=15;
    for(size_t i=0;i<16;++i)out->data.local[i]=0;
    size_t length=0;
    for(size_t i=0;i<count;++i)length+=parts[i].length;
    char *data=out->data.local;
    if(length>15){data=(char *)binding.allocate(length+1);out->data.heap=data;out->capacity=length;}
    size_t offset=0;
    for(size_t i=0;i<count;++i)
        for(size_t j=0;j<parts[i].length;++j)data[offset++]=parts[i].text[j];
    data[length]=0;out->length=length;return output;
}
static void *selected_definition(void *ui){
    uint32_t key=id(ui,0x38),index=key&0xffffff;
    void *object=*binding.fallback,*registry=*binding.registry;
    if(registry && index<id(registry,0x20)){
        void *candidate=ptr((const Byte *)ptr(registry,0x18)+(size_t)index*16,8);
        if(candidate && id(candidate,0x10)==key)object=candidate;
    }
    return ptr(object,0x20);
}
__declspec(dllexport) void *quadrant(void *definition,void *output,Byte selected,Byte active,Byte available,Byte border){
    Part name=definition_name(definition);
    if(name.length>INT64_MAX-31)return binding.original_quadrant(definition,output,selected,active,available,border);
    Part parts[6]={PART("GFX_"),name,PART("_quadrant"),
        {"_selected",selected?sizeof("_selected")-1:0},
        {"_border",selected&&border?sizeof("_border")-1:0},
        {active?"_3":available&&!border?"_2":"_1",sizeof("_1")-1}};
    return make(output,parts,6);
}
__declspec(dllexport) void *neutral(void *ui,void *output,void *definition,Byte border){
    int selected=selected_definition(ui)==definition;
    Part parts[3]={PART("GFX_quadrant_neutral"),{"_selected",selected?sizeof("_selected")-1:0},
        {"_border",selected&&border?sizeof("_border")-1:0}};
    return make(output,parts,3);
}
__declspec(dllexport) void *icon(void *patron,void *output,Byte hovered){
    const void *definition=ptr(patron,0x20);
    if(((const Byte *)definition)[0x80]){
        Part text=PART("GFX_undiscovered_patron_icon");return make(output,&text,1);
    }
    if(((const Byte *)patron)[0x180]==3){
        Part name=definition_name(definition);
        if(name.length>INT64_MAX-9)return binding.original_icon(patron,output,hovered);
        Part parts[3]={PART("GFX_"),name,PART("_icon")};return make(output,parts,3);
    }
    int64_t x=integer(patron,0x28),y=integer(patron,0x30);
    int same_sign=(x>0&&y>0)||(x<0&&y<0);
    Part parts[2]={{same_sign?"GFX_undiscovered_minor_patron_SW_NE":"GFX_undiscovered_minor_patron_NW_SE",
        sizeof("GFX_undiscovered_minor_patron_SW_NE")-1},
        {"_hovered",hovered?sizeof("_hovered")-1:0}};
    return make(output,parts,2);
}
