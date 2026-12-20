/* Stellaris4.6: render clip mode is byte0xb8; render flags moved to0xb9..0xbb. */
/* Own exact GUI visibility dispatch. No retained node state or skipped callbacks.
 * Known leaf methods have guarded machine code; other methods retain dispatch.
 */
#include <stdint.h>
typedef unsigned char Byte;
typedef void (*Action)(void *);
typedef void *(*Getter)(void *);
typedef struct {uint32_t version,size;Action hide_leaf;Getter list_get;} Bindings;
static Bindings binding;
static unsigned configured;
__declspec(dllexport) uint32_t configure(const Bindings *b){
    if(configured||!b||b->version!=1||b->size!=sizeof(Bindings)||!b->hide_leaf||!b->list_get)return 0;
    binding=*b;configured=1;return 1;
}
int native_entry(void *module,unsigned reason,void *reserved){
    (void)module;(void)reason;(void)reserved;return 1;
}
static void *ptr(const void *at,unsigned offset){return *(void *const *)((const Byte *)at+offset);}
static void *method(const void *at,unsigned offset){return ptr(ptr(at,0),offset);}
static void hide_render(Byte *node){
    Action hide=(Action)method(node,0x70);
    if(hide==binding.hide_leaf)node[0xb9]=0;
    else hide(node);
}
static void hide_scroll(void *node){
    void *scroll=ptr(node,0x1d8);
    if(scroll)((Action)method(scroll,0x78))(scroll);
}
__declspec(dllexport) void hide_text(Byte *node){
    node[9]=0;
    hide_render(ptr(node,0x128));
    hide_scroll(node);
}
static void hide_items(void *node,void *link){
    while(link){
        Byte *item=(Byte *)ptr(link,0)+0x48;
        ((Action)method(item,0x68))(item);
        link=ptr(link,0x10); /* A callback can replace the next entry. */
    }
    hide_render(ptr(node,0x1a0));
}
__declspec(dllexport) void hide_list(Byte *node){
    node[9]=0;
    Getter get=(Getter)method(node+0x108,0x58);
    void *header=get==binding.list_get?node+0x118:get(node+0x108);
    hide_items(node,ptr(header,8));
}
