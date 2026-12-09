/* ABI test client only. abi_probe seeds the callee-saved registers before a
 * real call, checks them and the stack afterwards, then restores its caller. */
#include "aui_edit.h"
#include "aui_native.h"
#include "aui_route.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FIELD(t,f,n) _Static_assert(offsetof(t, f) == n, #t "." #f)
_Static_assert(sizeof(AuiEdit) == 32 && sizeof(AuiWindowEvent) == 32, "64-bit ABI");
FIELD(AuiEdit, text, 0);
FIELD(AuiEdit, capacity, 8);
FIELD(AuiEdit, length, 12);
FIELD(AuiEdit, caret, 16);
FIELD(AuiEdit, anchor, 20);
FIELD(AuiEdit, offset, 24);
FIELD(AuiWindowEvent, kind, 0);
FIELD(AuiWindowEvent, x, 4);
FIELD(AuiWindowEvent, y, 8);
FIELD(AuiWindowEvent, value, 12);
FIELD(AuiWindowEvent, code, 16);
FIELD(AuiWindowEvent, modifiers, 20);
FIELD(AuiWindowEvent, unicode, 24);
FIELD(AuiWindowEvent, serial, 28);

typedef struct { uintptr_t arg[10], result; } Call;
FIELD(Call, result, 80);
typedef void (*Entry)(void);
extern int abi_probe(Entry, Call *);
extern void abi_bad(void);
extern void abi_ten(void);
extern int abi_callback(void *, int, const AuiMessage *);

static uintptr_t invoke(Entry target, Call frame) {
    assert(abi_probe(target, &frame) == 0);
    return frame.result;
}

#define ARG(p) ((uintptr_t)(p))
#define CALL(fn, ...) invoke((Entry)(fn), (Call){{__VA_ARGS__}, 0})
#define MAGIC(n) (UINT64_C(0x7172737475767700) + (n))

/* Called via a tail branch after the shim verifies entry SP alignment. */
uintptr_t abi_ten_body(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d,
                       uintptr_t e, uintptr_t f, uintptr_t g, uintptr_t h,
                       uintptr_t i, uintptr_t j) {
    const uintptr_t args[10] = {a,b,c,d,e,f,g,h,i,j};
    for (int n = 0; n < 10; ++n) assert(args[n] == MAGIC(n));
    return MAGIC(42);
}

typedef struct { const AuiMessage *message; unsigned visited; } Callback;
int abi_callback_body(void *data, int id, const AuiMessage *message) {
    Callback *cb = data;
    assert(cb->message == message && (id == 1 || id == 2));
    cb->visited = cb->visited * 10 + id;
    return id == 1;
}

int main(void) {
    Call empty = {0};
    /* Negative control: an intentionally broken test leaf clobbers one saved
     * register. This is safe exclusively through the restoring test shim. */
    assert(abi_probe(abi_bad, &empty) != 0);
    assert(CALL(abi_ten, MAGIC(0), MAGIC(1), MAGIC(2), MAGIC(3), MAGIC(4),
                MAGIC(5), MAGIC(6), MAGIC(7), MAGIC(8), MAGIC(9)) == MAGIC(42));

    AuiMessage message = {AUI_DOWN, 12, 13, 0, NULL};
    Callback cb = {&message, 0};
    AuiNode nodes[] = {
        {{0,0,40,40}, 0, 0, abi_callback, &cb},
        {{5,5,20,20}, 1, AUI_FOCUSABLE, abi_callback, &cb}
    };
    AuiRoute route = {0};
    assert((int)CALL(aui_dispatch, ARG(&route), ARG(nodes), 2, ARG(&message)) == 1);
    assert(cb.visited == 21 && route.capture == 2 && route.focus == 2);

    AuiEdit edit;
    char buffer[32];
    assert((int)CALL(aui_edit_init, ARG(&edit), ARG(buffer), sizeof buffer) == 1);
    assert((int)CALL(aui_edit_insert, ARG(&edit), ARG("a🙂")) == 1);
    assert((int)CALL(aui_edit_apply_ime, ARG(&edit), 4, 0, ARG("好")) == 1);
    assert(!strcmp(buffer, "a好") && edit.caret == 4 && edit.anchor == 4);

    uint32_t pixels[48 * 32], layer[48 * 32], scratch[48 * 32];
    AuiSurface surface = {pixels, 48, 32, 48};
    AuiRect box = {0, 0, 48, 32}, inner = {5, 5, 38, 22};
    AuiTheme theme = {0xff102030, 0xff223344, 0xff334455,
                      0xff445566, 0xff556677, 0xff667788};
    AuiControl button = {box, AUI_BUTTON, 0};
    memset(pixels, 0, sizeof pixels);
    CALL(aui_paint_dpi, ARG(&surface), ARG(&button), ARG(&theme), AUI_HOT, 144);
    assert(pixels[48 * 16 + 20] == theme.hover);
    assert((int)CALL(aui_glass, ARG(&surface), ARG(&box), 2, 1,
                     ARG((int32_t)0x80123456u), ARG(layer), ARG(scratch)) == 1);
    CALL(aui_edit_paint, ARG(&surface), ARG(&box), ARG(&inner), ARG(&edit),
         18, 5, 1, 1, ARG(&theme));
    assert(pixels[48 * 16 + 23] == theme.thumb);
    assert(pixels[48 * 16 + 15] == theme.hover);
    puts("ABI: offsets, saved registers, stack arguments and callbacks OK");
    return 0;
}
