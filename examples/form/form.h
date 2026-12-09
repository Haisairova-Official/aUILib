#ifndef SAMPLE_FORM_H
#define SAMPLE_FORM_H
/* Example application state. Compile with -include <build>/auimanifest.inc.
 * No application source is part of libaui. */
#include "aui_field.h"
#include "aui_history.h"
#include "aui_flex.h"
#include "aui_virtual.h"
#include "aui_actions.h"
#include "aui_touch.h"
#include "aui_native.h"
#include <stddef.h>

enum { FORM_PATH=1024, FORM_ROWS=256, FORM_ROW=144, FORM_HISTORY=6 };
enum { FORM_IDLE, FORM_PICK_SOURCE, FORM_PICK_OUTPUT, FORM_START, FORM_EDIT_SOURCE, FORM_EDIT_OUTPUT };
typedef struct {
    AuiField field;
    AuiEdit doc;
    AuiComposition ime;
    char path[FORM_PATH],mark[FORM_PATH];
#ifdef AUI_USE_HISTORY
    AuiHistory history;
    AuiEdit slots[FORM_HISTORY+1];
    char storage[FORM_HISTORY+1][FORM_PATH];
#endif
} PathField;
typedef struct Form {
    PathField path[2];
    int focus,unit,busy,progress,width,height;
    AuiRect frame[2],track,journal;
    AuiControl buttons[3];
    AuiInput input;
    AuiContact touches[4];
    char status[FORM_ROW];
#ifdef AUI_USE_MENU
    AuiMenu menu;
    AuiMenuSpec spec;
    int target;
#endif
#ifdef AUI_USE_VIRTUALLIST
#ifdef AUI_USE_SCROLLPAINT
    AuiScroll scroll;
    AuiRect bar;
#endif
    AuiVirtualList list;
    uint64_t base;
    int rows;
    char log[FORM_ROWS][FORM_ROW];
#endif
} Form;
typedef struct {
    void *host;
    void (*label)(void *,const AuiSurface *,const AuiRect *,const char *,const AuiFont *);
    void (*field)(void *,const AuiSurface *,PathField *,int);
} FormPainter;
int form_init(Form *);
int form_layout(Form *,int width,int height,int unit);
void form_focus(Form *,int id);
int form_edit(PathField *, AuiFieldEvent, AuiFieldView *);
int form_replace(Form *,int id,const char *text);
int form_action(Form *,int action);
int form_menu(Form *,int command,int x,int y);
int form_tap(Form *,int x,int y);
int form_touch(Form *,const AuiTouchEvent *);
int form_begin(Form *);
void form_note(Form *,const char *line);
void form_update(Form *,int progress,const char *line,int done);
void form_scroll(Form *,int delta);
void form_draw(Form *,const AuiSurface *,const FormPainter *);
#if defined(AUI_PLATFORM_WLFRAME) && defined(AUI_USE_DAMAGE) && defined(AUI_USE_SCROLLPAINT)
#define FORM_DAMAGE 1
void form_draw_journal(Form *,const AuiSurface *,const FormPainter *);
#endif
#endif
