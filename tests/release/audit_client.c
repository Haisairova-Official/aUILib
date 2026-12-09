/* Consumer-only ABI and dead-code-elimination check, never in aUILib. */
#include "aui_widgets.h"
#include "aui_native.h"
#include "aui_geometry.h"
#include "aui_route.h"
#include <stddef.h>
_Static_assert(sizeof(void *)==8 && sizeof(int)==4, "64-bit pointer ABI");
_Static_assert(sizeof(AuiSurface)==24 && offsetof(AuiSurface,stride)==16, "surface ABI");
_Static_assert(sizeof(AuiEdit)==32 && offsetof(AuiEdit,caret)==16, "editor ABI");
_Static_assert(sizeof(AuiWindowEvent)==32 && offsetof(AuiWindowEvent,serial)==28, "event ABI");
_Static_assert(sizeof(AuiSemantic)==64 && offsetof(AuiSemantic,level)==60, "semantics ABI");
_Static_assert(sizeof(AuiMessage)==24 && offsetof(AuiMessage,text)==16, "handler ABI");
#ifdef _WIN32
#define ENTRY audit_entry
#else
#define ENTRY main
#endif
int ENTRY(void) {
    int value = 6;
#ifdef AUDIT_EMPTY
    return value != 6;
#else
    return aui_step(&value,0,10,8)!=1 || value!=10;
#endif
}
