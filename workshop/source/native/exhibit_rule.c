#include <stdint.h>
#include <stddef.h>
#define EXPORT __declspec(dllexport)
typedef uint8_t (*Original)(const void *, const void *, void *);
typedef struct { uint32_t version, size; uintptr_t base; Original original; } Config;
static Config config;

int native_entry(void *module, unsigned reason, void *reserved) {
    (void)module; (void)reason; (void)reserved; return 1;
}
static uintptr_t pointer(const void *object, size_t offset) {
    return *(const uintptr_t *)((const uint8_t *)object+offset);
}
static uint32_t integer(const void *object, size_t offset) {
    return *(const uint32_t *)((const uint8_t *)object+offset);
}
static uint8_t byte(const void *object, size_t offset) {
    return *((const uint8_t *)object+offset);
}
static int node(const void *object, uintptr_t vtable) {
    return object && pointer(object,0)==config.base+vtable &&
        byte(object,8)==0 && pointer(object,0x30)==0;
}
static const uintptr_t *children(const void *object, uintptr_t vtable, uint32_t count) {
    if (!node(object,vtable) || integer(object,0x8c)!=count) return NULL;
    return (const uintptr_t *)pointer(object,0x80);
}
static const void *only_child(const void *object, uintptr_t vtable) {
    const uintptr_t *items=children(object,vtable,1);
    return items ? (const void *)items[0] : NULL;
}
static int static_archive(const void *object) {
    if (!node(object,0x2767ae8) || byte(object,0xe0)!=1 || byte(object,0xe8)!=1) return 0;
    const void *either=only_child((const void *)pointer(object,0xd0),0x2534738);
    const uintptr_t *items=children(either,0x275d760,2);
    if (!items || !node((const void *)items[0],0x2759380) ||
        !node((const void *)items[1],0x27512c0)) return 0;
    return pointer((const void *)items[1],0x248)==0;
}
static int pure_rule(const void *manager) {
    typedef const void *(*Lookup)(const void *,uint32_t);
    const void *rule=((Lookup)(config.base+0x64bb90))((const uint8_t *)manager+0x30,166);
    if (integer(rule,0)!=166) return 0;
    const uintptr_t *items=children((const uint8_t *)rule+8,0x2534830,3);
    if (!items) return 0;
    const void *exists=only_child((const void *)items[0],0x2750850);
    const void *tech=only_child((const void *)items[1],0x2767710);
    const void *archive=only_child((const void *)items[2],0x2767710);
    if (!node(exists,0x2765e10) || integer(exists,0xe0)!=0x2cba || pointer(exists,0x200)) return 0;
    return node(tech,0x2750d10) && static_archive(archive);
}
static int registered_country(const void *country) {
    if (!country || pointer(country,0x18)!=config.base+0x258c168) return 0;
    const void *registry=(const void *)pointer((const void *)config.base,0x335a1e8);
    if (!registry) return 0;
    uint32_t id=integer(country,0x20), index=id&0xffffff;
    if (index>=integer(registry,0x20)) return 0;
    const void *rows=(const void *)pointer(registry,0x18);
    return rows && pointer(rows,(size_t)index*16+8)==(uintptr_t)country;
}
EXPORT int bind(const Config *value) {
    if (!value || value->version!=1 || value->size!=sizeof(Config)) return 0;
    if (!value->base || !value->original || config.original) return 0;
    config=*value;
    return 1;
}
EXPORT uint8_t reuse(const void *manager, const void *country, void *tooltip, uint32_t previous) {
    if (!config.original) return 0;
    if (previous==1 && !tooltip && !byte((const void *)config.base,0x339b42b) &&
        manager && registered_country(country) && pure_rule(manager)) return 1;
    return config.original(manager,country,tooltip);
}
