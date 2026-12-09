/* SDK-free P10 ABI harness. Calls the generated device/simulator ARM64 code
 * through fixture.h. UIKit and filesystem access are explicit test doubles. */
#include "aui_ios_picker.h"
#include "aui_ios_access.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>

_Static_assert(sizeof(AuiIosAccessItem)==72 && offsetof(AuiIosAccessItem,field)==64,"item");
_Static_assert(sizeof(AuiMessage)==24 && offsetof(AuiMessage,value)==12,"callback");
typedef uintptr_t Word;
typedef struct { double x,y,w,h; } Rect;
typedef struct { Word self; const char *sel; Word a,b,c,d; Rect r; } Call;
typedef int (*Method)(void *,const char *,...);
typedef struct { const char *name; Method method; } Entry;
typedef struct {
    Word prefix[4], ivar[3], traits;
    const char *label,*value;
    Rect frame;
} Element;
typedef struct { int count; Element *elements[16]; } Array;
static Entry methods[12];
static int nmeth,main_thread=1,context,controller,sheet,presenter,type_array,url_list,url;
static Word delegate[5],picker_delegate,sheet_delegate,container,window,location;
static int pending,denied,grants,stops,dismissals,refs,controller_refs,url_refs,empty;
static int completed,status,close_during_callback,selected_type,live=1;
static void *request;
static Word file_type=24,folder_type=25;
static Element elements[32],native;
static int allocated,notifications,activations,voice,secure,editable;
static Element *last_notification;
static Array arrays[32],*published;
static int array_count;
static char strings[128][80];
static int string_count;
static Word button=1,selected=2,disabled=4,progress=8,label=16,layout_changed=83;
extern void mock_dispatch(void);

static Method find(const char *name) {
    for(int i=0;i<nmeth;i++)if(!strcmp(methods[i].name,name))return methods[i].method;
    fprintf(stderr,"unknown selector %s\n",name);
    abort();
}
static Word add_method(Word cls,const char *name,Method f,const char *types) {
    assert(cls && name && f && types && nmeth<12);
    methods[nmeth++]=(Entry){name,f};
    return 1;
}
static Word add_ivar(Word cls,const char *name,Word size,int align,const char *types) {
    assert(cls && !strcmp(name,"_auiSemanticState") && size==24 && align==3 && !strcmp(types,"[24C]"));
    return 1;
}
static Word as_is(Word a) { return a; }
static Word new_class(Word cls,Word name,Word extra) { assert(cls && !extra);return name; }
static Word main_check(void) { return main_thread; }
static Word ivar_offset(void) { return 32; }
static void noop(void) {}
static Word instance(const char *name,Word bytes) {
    assert(!strcmp(name,"AuiAsmDocumentDelegateV1") && bytes==sizeof(delegate) && !refs);
    memset(delegate,0,sizeof(delegate));
    ++refs;
    return (Word)delegate;
}
static Word retain(Word obj) {
    if(obj==(Word)delegate)++refs;
    if(obj==(Word)&url)++url_refs;
    return obj;
}
static void release(Word obj) {
    if(obj==(Word)delegate)assert(--refs>=0);
    if(obj==(Word)&controller)assert(--controller_refs>=0);
    if(obj==(Word)&url)assert(--url_refs>=0);
}
static void post(unsigned kind,Element *item) {
    assert(kind==layout_changed && published);
    int found=0;
    for(int i=0;i<published->count;i++)if(published->elements[i]==item)found=1;
    assert(found && item);
    last_notification=item;
    ++notifications;
}

void mock_send(Call *c) {
    const char *s=c->sel;
    Word self=c->self;
    Element *el=(Element *)self;
    c->self=0;c->sel=NULL;
#define IS(n) (!strcmp(s,n))
    if(IS("alloc")) {
        if(!strcmp((const char *)self,"UIDocumentPickerViewController")) {
            assert(!controller_refs);
            ++controller_refs;
            c->self=(Word)&controller;
        } else {
            assert(!strcmp((const char *)self,"AuiAsmAccessibilityElementV1"));
            assert(allocated<32);
            c->self=(Word)&elements[allocated++];
        }
    } else if(IS("presentedViewController")) c->self=pending?(Word)&controller:0;
    else if(IS("viewIfLoaded")) c->self=(Word)&container;
    else if(IS("window")) c->self=live?(Word)&window:0;
    else if(IS("init")) c->self=self;
    else if(IS("arrayWithObject:")) {
        assert(c->a==file_type || c->a==folder_type);
        selected_type=c->a;
        c->self=(Word)&type_array;
    } else if(IS("initForOpeningContentTypes:asCopy:")) {
        assert(self==(Word)&controller && c->a==(Word)&type_array && !c->b);
        c->self=self;
    } else if(IS("setDelegate:")) {
        assert(c->a==0 || c->a==(Word)delegate);
        if(self==(Word)&sheet)sheet_delegate=c->a;
        else {assert(self==(Word)&controller);picker_delegate=c->a;}
    } else if(IS("presentViewController:animated:completion:")) {
        assert(self==(Word)&presenter && c->a==(Word)&controller && c->b==1 && !c->c);
        assert(!pending && picker_delegate);
        pending=1;
    } else if(IS("presentationController")) c->self=(Word)&sheet;
    else if(IS("dismissViewControllerAnimated:completion:")) {
        assert(!picker_delegate && !sheet_delegate && !c->a && !c->b);
        pending=0;
        ++dismissals;
    } else if(IS("firstObject")) {assert(self==(Word)&url_list);c->self=empty?0:(Word)&url;}
    else if(IS("startAccessingSecurityScopedResource")) {
        assert(self==(Word)&url && !url_refs);
        ++grants;
        c->self=!denied;
    } else if(IS("stopAccessingSecurityScopedResource")) {
        assert(self==(Word)&url && url_refs==1);
        ++stops;
    } else if(IS("accessibilityElements")) c->self=(Word)published;
    else if(IS("isAccessibilityElement")) c->self=0;
    else if(IS("contentScaleFactor")) c->r.x=2;
    else if(IS("arrayWithCapacity:")) {
        assert(c->a<=16 && array_count<32);
        c->self=(Word)&arrays[array_count++];
    } else if(IS("stringWithUTF8String:")) {
        /* The protected node's value is an invalid sentinel address. */
        assert(c->a>4096 && string_count<128);
        if(!strcmp((char *)c->a,"!invalid"))return;
        assert(strlen((char *)c->a)<sizeof(strings[0]));
        c->self=(Word)strcpy(strings[string_count++],(char *)c->a);
    } else if(IS("initWithAccessibilityContainer:")) {
        assert(c->a==(Word)&container);
        c->self=self;
    } else if(IS("addObject:")) {
        Array *a=(Array *)self;
        assert(c->a && a->count<16);
        a->elements[a->count++]=(Element *)c->a;
    } else if(IS("superview")) {assert(el==&native); c->self=(Word)&container;}
    else if(IS("isSecureTextEntry")) {assert(el==&native);c->self=secure;}
    else if(IS("isEditable")) {assert(el==&native);c->self=editable;}
    else if(IS("setAccessibilityLabel:")) el->label=(const char *)c->a;
    else if(IS("setAccessibilityValue:")) el->value=(const char *)c->a;
    else if(IS("setAccessibilityFrameInContainerSpace:")) el->frame=c->r;
    else if(IS("setIsAccessibilityElement:")) assert(c->a==1);
    else if(IS("setAccessibilityTraits:")) el->traits=c->a;
    else if(IS("setAccessibilityElements:")) {
        assert(self==(Word)&container);
        published=(Array *)c->a;
    } else {fprintf(stderr,"unexpected selector %s\n",s);abort();}
#undef IS
}
static void *resolve(const char *name) {
#define BIND(n,f) if(!strcmp(name,#n))return (void *)(f)
    BIND(pthread_main_np,main_check);
    BIND(objc_allocateClassPair,new_class);
    BIND(objc_registerClassPair,noop);
    BIND(objc_disposeClassPair,abort);
    BIND(objc_getClass,as_is);
    BIND(sel_registerName,as_is);
    BIND(class_getInstanceVariable,as_is);
    BIND(ivar_getOffset,ivar_offset);
    BIND(class_addIvar,add_ivar);
    BIND(class_addMethod,add_method);
    BIND(class_createInstance,instance);
    BIND(object_getIndexedIvars,as_is);
    BIND(objc_msgSend,mock_dispatch);
    BIND(objc_release,release);
    BIND(objc_retain,retain);
    BIND(UTTypeData,&file_type);
    BIND(UTTypeFolder,&folder_type);
    BIND(calloc,calloc);
    BIND(free,free);
    BIND(UIAccessibilityLayoutChangedNotification,&layout_changed);
    BIND(UIAccessibilityPostNotification,post);
    BIND(UIAccessibilityTraitButton,&button);
    BIND(UIAccessibilityTraitSelected,&selected);
    BIND(UIAccessibilityTraitNotEnabled,&disabled);
    BIND(UIAccessibilityTraitUpdatesFrequently,&progress);
    BIND(UIAccessibilityTraitStaticText,&label);
#undef BIND
    fprintf(stderr,"unmocked import %s\n",name);
    abort();
}
#define API(X) X(ios_picker_open) X(ios_picker_cancel) X(ios_picker_url) X(ios_picker_close) \
               X(ios_access_create) X(ios_access_update) X(ios_access_destroy)
#include "fixture.h"

static int callback(void *ctx,int id,const AuiMessage *m) {
    assert(ctx==&context && !m->x && !m->y && !m->text);
    if(m->type==AUI_IOS_PICK_RESULT) {
        assert(id==17 && !picker_delegate && !sheet_delegate);
        assert((ios_picker_url(request)==&url)==(m->value==AUI_IOS_PICK_GRANTED));
        assert(!ios_picker_cancel(request));
        status=m->value;
        ++completed;
        if(close_during_callback)ios_picker_close(request);
    } else if(m->type==AUI_IOS_ACCESS_ACTIVATE) {
        assert(id==1 && m->value==77);
        ++activations;
    } else {
        assert(m->type==AUI_IOS_ACCESS_FOCUS && id==1 && m->value==77);
        ++voice;
    }
    return 1;
}
static void open_picker(int type) {
    request=ios_picker_open(&presenter,type,17,callback,&context);
    assert(request==delegate && refs==1 && pending && sheet_delegate && picker_delegate);
    assert(selected_type==(int)(type==1?file_type:folder_type));
    assert(!ios_picker_url(request));
    assert(!ios_picker_open(&presenter,type,17,callback,&context));
}
static void finish_picker(void) {
    if(!close_during_callback)ios_picker_close(request);
    assert(!refs && !url_refs && !controller_refs && !pending);
}
static void picker_cases(void) {
    assert(!ios_picker_open(NULL,1,17,callback,&context));
    assert(!ios_picker_open(&presenter,3,17,callback,&context));
    assert(!ios_picker_open(&presenter,1,0,callback,&context));
    assert(!ios_picker_open(&presenter,1,17,NULL,&context));
    main_thread=0;
    assert(!ios_picker_open(&presenter,1,17,callback,&context));
    main_thread=1;live=0;
    assert(!ios_picker_open(&presenter,1,17,callback,&context));
    live=1;
    open_picker(AUI_IOS_PICK_FOLDER);
    const char *picked="documentPicker:didPickDocumentsAtURLs:";
    const char *cancel="documentPickerWasCancelled:";
    const char *sheet_end="presentationControllerDidDismiss:";
    find(picked)(request,picked,&location,&url_list);
    assert(!completed && !grants);
    pending=0;
    find(picked)(request,picked,&controller,&url_list);
    assert(completed==1 && grants==1 && !stops && status==AUI_IOS_PICK_GRANTED);
    assert(ios_picker_url(request)==&url && url_refs==1);
    find(picked)(request,picked,&controller,&url_list);
    find(cancel)(request,cancel,&controller);
    assert(completed==1 && grants==1);
    finish_picker();
    assert(stops==1);
    open_picker(AUI_IOS_PICK_FILE);
    denied=1;pending=0;
    find(picked)(request,picked,&controller,&url_list);
    assert(completed==2 && status==AUI_IOS_PICK_DENIED);
    finish_picker();
    assert(grants==2 && stops==1);
    denied=0;empty=1;
    open_picker(1);pending=0;
    find(picked)(request,picked,&controller,&url_list);
    assert(completed==3 && status==AUI_IOS_PICK_INVALID);
    finish_picker();empty=0;
    open_picker(1);pending=0;
    find(cancel)(request,cancel,&controller);
    assert(completed==4 && status==AUI_IOS_PICK_CANCELLED);
    finish_picker();
    open_picker(1);pending=0;
    find(sheet_end)(request,sheet_end,&sheet);
    find(cancel)(request,cancel,&controller);
    assert(completed==5 && status==AUI_IOS_PICK_CANCELLED);
    finish_picker();
    open_picker(1);
    assert(ios_picker_cancel(request)==1 && !ios_picker_cancel(request));
    assert(completed==6 && status==AUI_IOS_PICK_CANCELLED && dismissals==1);
    finish_picker();
    open_picker(1);
    finish_picker();
    assert(completed==6 && dismissals==2);
    close_during_callback=1;
    open_picker(1);pending=0;
    find(picked)(request,picked,&controller,&url_list);
    assert(completed==7 && grants==3 && stops==2);
    finish_picker();
    open_picker(1);
    assert(ios_picker_cancel(request)==1);
    assert(completed==8 && dismissals==3);
    finish_picker();
}

static void accessibility_cases(void) {
    assert(!ios_access_create(NULL,callback,NULL));
    void *b=ios_access_create(&container,callback,&context);
    assert(b);
    AuiIosAccessItem nodes[]={
        {{.id=1,.role=AUI_ROLE_BUTTON,.flags=AUI_SEM_FOCUSED,.bounds={8,10,120,44},
          .name="开始",.action=77},NULL},
        {{.id=2,.role=AUI_ROLE_PROGRESS,.bounds={80,2,20,10},.name="进度",.level=755},NULL},
        {{.id=3,.role=AUI_ROLE_FIELD,.flags=AUI_SEM_PROTECTED,.bounds={0,0,100,20},
          .name="口令",.value=(const char *)1,.caret=22,.anchor=14},NULL},
        {{.id=4,.role=AUI_ROLE_LABEL,.flags=AUI_SEM_HIDDEN},NULL}
    };
    const char *act="accessibilityActivate",*focus="accessibilityElementDidBecomeFocused";
    const char *lost="accessibilityElementDidLoseFocus";
    assert(!ios_access_update(b,NULL,1) && !ios_access_update(b,nodes,-1));
    main_thread=0;
    assert(!ios_access_update(b,nodes,4));
    main_thread=1;
    assert(ios_access_update(b,nodes,4) && published->count==3 && notifications==1);
    Element *run=published->elements[0],*bar=published->elements[1],*secret=published->elements[2];
    assert(run==last_notification && run->traits==button && !strcmp(run->label,"开始"));
    assert(run->frame.x==4 && run->frame.y==5 && run->frame.w==60 && run->frame.h==22);
    assert((bar->traits&progress) && !strcmp(bar->value,"76%"));
    assert(!secret->value && !strcmp(secret->label,"口令") && !find(act)(secret,act));
    assert(find(act)(run,act)==1 && activations==1);
    find(focus)(run,focus);find(focus)(run,focus);
    assert(voice==1);
    nodes[1].semantic.level=1000;
    assert(ios_access_update(b,nodes,4) && published->elements[0]==run && notifications==1);
    assert(!strcmp(bar->value,"100%") && allocated==3);
    find(lost)(run,lost);find(focus)(run,focus);
    assert(voice==2);
    nodes[0].semantic.flags=AUI_SEM_DISABLED|AUI_SEM_CHECKED;
    nodes[1].semantic.flags=AUI_SEM_FOCUSED;
    nodes[1].semantic.value="已完成";
    assert(ios_access_update(b,nodes,4) && notifications==2 && last_notification==bar);
    assert(run->traits==(button|disabled|selected) && !find(act)(run,act) && activations==1);
    assert(!strcmp(bar->value,"已完成"));
    Array *old=published;
    nodes[0].semantic.id=2;
    assert(!ios_access_update(b,nodes,4) && published==old);
    nodes[0].semantic.id=1;
    nodes[2].semantic.flags|=AUI_SEM_FOCUSED;
    assert(!ios_access_update(b,nodes,4) && published==old);
    nodes[2].semantic.flags=AUI_SEM_PROTECTED;
    nodes[0].semantic.name="!invalid";
    assert(!ios_access_update(b,nodes,4) && published==old);
    nodes[0].semantic.name="恢复";
    nodes[2].field=&native;
    assert(!ios_access_update(b,nodes,4) && published==old);
    secure=1;
    assert(ios_access_update(b,nodes,4) && published->elements[2]==&native);
    assert(!strcmp(native.label,"口令") && !native.value && notifications==2);
    nodes[2].semantic.flags|=AUI_SEM_DISABLED;
    editable=1;
    assert(!ios_access_update(b,nodes,4));
    editable=0;
    assert(ios_access_update(b,nodes,4));
    assert(ios_access_update(b,NULL,0) && !published->count && notifications==2);
    assert(!find(act)(run,act));
    find(focus)(run,focus);
    assert(voice==2);
    nodes[0].semantic.flags=AUI_SEM_FOCUSED;
    assert(ios_access_update(b,nodes,1) && notifications==3);
    Element *new_run=published->elements[0];
    assert(new_run!=run && find(act)(new_run,act) && activations==2);
    ios_access_destroy(b);
    assert(!published && !find(act)(new_run,act) && activations==2);
}

int main(int argc,char **argv) {
    setrlimit(RLIMIT_CORE,&(struct rlimit){0,0});
    assert(argc==3);
    FILE *image=fopen(argv[1],"rb"),*meta=fopen(argv[2],"r");
    assert(image && meta);
    load(image,meta);fclose(image);fclose(meta);
    picker_cases();
    accessibility_cases();
    puts("QEMU Mach-O services: URL grants, cancellation, redaction, focus and action checks passed (mock imports).");
    return 0;
}
