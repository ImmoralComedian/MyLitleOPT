/* Own adapters for three archive UI call sites. No result survives the call.
 * Preserve the engine's generational ID rules, fallback object, pointer snapshot,
 * predicate ordering and output-vector ownership. No simulation hooks.
 */
#include <stdint.h>
#include <stddef.h>
typedef unsigned char Byte;
typedef int32_t (*Count)(void *, int32_t, Byte);
typedef void *(*Collect)(void *, void *, int32_t, Byte);
typedef void *(*Allocate)(size_t);
typedef Byte (*Predicate)(void *);
typedef struct {
    uint32_t version, size;
    void **registry, **fallback, *vtable;
    Count original_count;
    Collect original_collect;
    Allocate allocate;
} Bindings;
typedef struct { void *vtable; void **data; int32_t capacity, count; } Vector;
typedef struct { const uint32_t *data; int32_t count; } Ids;
static Bindings binding;
static uint32_t configured;
int native_entry(void *module, unsigned int reason, void *reserved) {
    (void)module; (void)reason; (void)reserved; return 1;
}
__declspec(dllexport) uint32_t configure(const Bindings *value) {
    if (configured || !value || value->version != 1 || value->size != sizeof(Bindings) ||
        !value->registry || !value->fallback || !value->vtable || !value->original_count ||
        !value->original_collect || !value->allocate) return 0;
    binding = *value; configured = 1; return 1;
}
static void *ptr(const void *p, size_t offset) { return *(void *const *)((const Byte *)p+offset); }
static int32_t integer(const void *p, size_t offset) { return *(const int32_t *)((const Byte *)p+offset); }
static uint32_t natural(const void *p, size_t offset) { return *(const uint32_t *)((const Byte *)p+offset); }
static Ids category_ids(const void *module, int32_t kind) {
    Ids result = {0, 0};
    if (kind >= 0 && kind < integer(module, 0x34)) {
        const Byte *record = (const Byte *)ptr(module, 0x28) + (size_t)kind * 24;
        result.data = (const uint32_t *)ptr(record, 8);
        result.count = integer(record, 20);
    }
    return result;
}
static void resolve(const Ids *ids, void **out) {
    void *registry = *binding.registry;
    void *fallback = *binding.fallback;
    for (int32_t i=0; i<ids->count; ++i) {
        uint32_t id = ids->data[i], index = id & 0xffffff;
        void *object = fallback;
        if (registry && index < natural(registry, 0x20)) {
            void *candidate = ptr((const Byte *)ptr(registry, 0x18) + (size_t)index * 16, 8);
            if (candidate && natural(candidate, 0x10) == id) object = candidate;
        }
        out[i] = object;
    }
}
__declspec(dllexport) int32_t count_category(void *module, int32_t kind, Byte storage) {
    if (storage) return binding.original_count(module, kind, storage);
    Ids ids = category_ids(module, kind);
    if ((uint32_t)ids.count > 128) return binding.original_count(module, kind, storage);
    void *snapshot[128];
    resolve(&ids, snapshot);
    int32_t result = 0;
    for (int32_t i=0; i<ids.count; ++i) {
        Byte *subobject = (Byte *)snapshot[i]+0x20;
        Predicate available = (Predicate)ptr(ptr(subobject, 0), 0x38);
        if (available(subobject)) ++result;
    }
    return result;
}
__declspec(dllexport) void *collect_category(void *module, void *output, int32_t kind, Byte storage) {
    if (storage) return binding.original_collect(module, output, kind, storage);
    Ids ids = category_ids(module, kind);
    if (ids.count < 0) return binding.original_collect(module, output, kind, storage);
    Vector *vector = (Vector *)output;
    vector->vtable = binding.vtable;
    vector->data = 0; vector->capacity = 0; vector->count = 0;
    if (ids.count) {
        void **data = (void **)binding.allocate((size_t)ids.count * sizeof(void *));
        resolve(&ids, data);
        vector->data = data; vector->capacity = ids.count; vector->count = ids.count;
    }
    return output;
}
