/* Standalone TEST application, never linked into the assembly library.
 * Exercises real platform objects on a disposable emulator. */
#include "aui_android_host.h"
#include "aui_android_access.h"
#include "aui_android_picker.h"
#include "aui_android_ime.h"
#include <android/log.h>
#include <android/native_activity.h>
#include <stdlib.h>
#include <android/looper.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include <string.h>

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "aui-p10", __VA_ARGS__)
#define REQUIRE(c) do { if (!(c)) { LOG("FAIL %d %s", __LINE__, #c); abort(); } } while (0)
#define COUNT(a) ((int)(sizeof(a)/sizeof(*(a))))
typedef struct { void *access,*edit; int actions,done,activated,timer,lastFocus; } Probe;
static const AuiSemantic controls[] = {
    {1,0,AUI_ROLE_BUTTON,AUI_SEM_FOCUSED,{50,100,600,100},"选择目录",NULL,101,0,0,0},
    {2,0,AUI_ROLE_FIELD,0,{50,220,600,100},"名称","中文🌷",102,10,3,0},
    {3,0,AUI_ROLE_FIELD,AUI_SEM_PROTECTED,{50,340,600,100},"密码",(char*)1,0,123,123,99},
    {4,0,AUI_ROLE_PROGRESS,0,{50,460,600,100},"进度",NULL,0,0,0,630},
    {5,0,AUI_ROLE_TOGGLE,AUI_SEM_CHECKED|AUI_SEM_DISABLED,{50,580,600,100},"开关",NULL,105,0,0,0},
    {6,0,AUI_ROLE_LIST,AUI_SEM_HIDDEN,{50,700,600,100},"Hidden",NULL,0,0,0,0},
    {7,6,AUI_ROLE_ITEM,0,{50,700,600,100},"Hidden child",NULL,107,0,0,0},
    {8,0,AUI_ROLE_BUTTON,0,{50,820,600,100},"启动",NULL,108,0,0,0},
};
static jmethodID method(JNIEnv *e, jobject o, const char *name, const char *sig) {
    jclass c=(*e)->GetObjectClass(e,o);
    jmethodID m=(*e)->GetMethodID(e,c,name,sig);
    REQUIRE(m && !(*e)->ExceptionCheck(e));
    (*e)->DeleteLocalRef(e,c);
    return m;
}
#define NODE "Landroid/view/accessibility/AccessibilityNodeInfo;"
#define OBJ(o,n,s,...) (*e)->CallObjectMethod(e,o,method(e,o,n,s),##__VA_ARGS__)
#define BOOL(o,n) (*e)->CallBooleanMethod(e,o,method(e,o,n,"()Z"))
#define INT(o,n) (*e)->CallIntMethod(e,o,method(e,o,n,"()I"))
#define ACTION(id,op) (*e)->CallBooleanMethod(e,a,act,id,op,NULL)
#define GET(id) OBJ(a,"createAccessibilityNodeInfo","(I)" NODE,id)
/* Diagnostic sampling exists only in this test app. It lets a real service
 * keep exclusive use of accessibility while we observe focus transitions. */
static int sample(int fd,int events,void *data) {
    ANativeActivity *app=data;
    Probe *p=aui_android_data(app);
    JNIEnv *e=app->env;
    uint64_t ticks;
    REQUIRE((events&ALOOPER_EVENT_INPUT) && read(fd,&ticks,sizeof ticks)==sizeof ticks);
    REQUIRE((*e)->PushLocalFrame(e,32)==0);
    jobject a=p->access;
    int id=0;
    for(int i=1;i<=8;i++) {
        jobject n=GET(i);
        if(n && BOOL(n,"isAccessibilityFocused")) id=i;
    }
    if(id!=p->lastFocus) {
        LOG("TalkBack focus=%d",id);
        p->lastFocus=id;
    }
    if(p->edit) {
        char text[128];
        int len=aui_android_ime_read(app,p->edit,text,sizeof text,NULL);
        if(len>10) {
            LOG("PASS edited bytes=%d",len);
            REQUIRE(aui_android_ime_close(app,p->edit));
            p->edit=NULL;
        }
    }
    REQUIRE(!(*e)->ExceptionCheck(e));
    (*e)->PopLocalFrame(e,NULL);
    return 1;
}
static void verify(ANativeActivity *app,Probe *p) {
    JNIEnv *e=app->env;
    REQUIRE((*e)->PushLocalFrame(e,64)==0);
    for(int i=0;i<10;i++) {
        void *a=aui_android_access_open(app);
        REQUIRE(a && aui_android_access_close(app,a)==1);
    }
    jobject a=p->access=aui_android_access_open(app);
    REQUIRE(a);
    REQUIRE(!aui_android_access_update(app,a,NULL,-1));
    REQUIRE(!aui_android_access_update(app,a,NULL,1));
    AuiSemantic many[128];
    for(int i=0;i<COUNT(many);i++) {
        many[i]=controls[1];
        many[i].id=i+1;
    }
    REQUIRE(aui_android_access_update(app,a,many,COUNT(many)));
    REQUIRE(GET(128) && !GET(129));
    REQUIRE(aui_android_access_update(app,a,NULL,0));
    REQUIRE(!GET(128));
    REQUIRE(aui_android_access_update(app,a,controls,COUNT(controls)));
    REQUIRE(aui_android_access_update(app,a,controls,COUNT(controls)));
    many[1].id=many[0].id;
    REQUIRE(!aui_android_access_update(app,a,many,COUNT(many)));
    REQUIRE(!aui_android_access_update(app,a,controls+6,1));
    jobject root=GET(-1);
    REQUIRE(root && INT(root,"getChildCount")==6);
    jobject node=GET(2);
    REQUIRE(node && BOOL(node,"isEditable"));
    REQUIRE(INT(node,"getTextSelectionStart")==1 && INT(node,"getTextSelectionEnd")==4);
    node=GET(3);
    REQUIRE(BOOL(node,"isPassword") && !OBJ(node,"getText","()Ljava/lang/CharSequence;"));
    REQUIRE(INT(node,"getTextSelectionStart")==-1 && INT(node,"getTextSelectionEnd")==-1);
    node=GET(4);
    jobject range=OBJ(node,"getRangeInfo","()Landroid/view/accessibility/AccessibilityNodeInfo$RangeInfo;");
    REQUIRE(range && (*e)->CallFloatMethod(e,range,method(e,range,"getCurrent","()F"))==63);
    REQUIRE((*e)->CallFloatMethod(e,range,method(e,range,"getMax","()F"))==100);
    REQUIRE(INT(range,"getType")==2);
    node=GET(5);
    REQUIRE(BOOL(node,"isChecked") && !BOOL(node,"isEnabled"));
    REQUIRE(!GET(6) && !GET(7));
    jmethodID act=method(e,a,"performAction","(IILandroid/os/Bundle;)Z");
    REQUIRE(!ACTION(5,16) && !ACTION(7,16) && !ACTION(0,16));
    REQUIRE(!ACTION(1,1) && !ACTION(2,2) && !ACTION(2,42));
    REQUIRE(ACTION(2,64) && !ACTION(2,64));
    REQUIRE(OBJ(a,"findFocus","(I)" NODE,2));
    REQUIRE(ACTION(2,128) && !ACTION(2,128));
    REQUIRE(!OBJ(a,"findFocus","(I)" NODE,2));
    REQUIRE(ACTION(2,1) && ACTION(1,2) && ACTION(8,16) && p->actions==3);
    REQUIRE(!(*e)->ExceptionCheck(e));
    (*e)->PopLocalFrame(e,NULL);
    p->timer=timerfd_create(CLOCK_MONOTONIC,TFD_CLOEXEC|TFD_NONBLOCK);
    REQUIRE(p->timer>=0);
    struct itimerspec every={{0,200000000},{0,200000000}};
    REQUIRE(timerfd_settime(p->timer,0,&every,NULL)==0);
    REQUIRE(ALooper_addFd(ALooper_forThread(),p->timer,ALOOPER_POLL_CALLBACK,ALOOPER_EVENT_INPUT,sample,app)==1);
    LOG("PASS provider nodes=128 redaction hidden disabled focus actions progress lifetime");
}
static int grants(ANativeActivity *app) {
    JNIEnv *e=app->env;
    REQUIRE((*e)->PushLocalFrame(e,8)==0);
    jobject r=OBJ(app->clazz,"getContentResolver","()Landroid/content/ContentResolver;");
    jobject g=OBJ(r,"getPersistedUriPermissions","()Ljava/util/List;");
    int n=INT(g,"size");
    REQUIRE(!(*e)->ExceptionCheck(e));
    (*e)->PopLocalFrame(e,NULL);
    return n;
}
static void result(ANativeActivity *app) {
    AuiAndroidTree q={0};
    int state=aui_android_tree_result(app,&q);
    REQUIRE(state>=0);
    LOG("chooser result=%d flags=%d bytes=%d",state,q.flags,q.bytes);
    if(state!=AUI_TREE_READY) return;
    REQUIRE(q.bytes>10 && (q.flags&65)==65);
    char shortBuf[2]={1,2};
    int n=q.bytes;
    q.uri=shortBuf;
    q.capacity=2;
    REQUIRE(aui_android_tree_result(app,&q)==2 && q.bytes==n && !shortBuf[0] && shortBuf[1]==2);
    q.capacity=n+1;
    q.uri=malloc(q.capacity);
    REQUIRE(q.uri && aui_android_tree_result(app,&q)==2 && (int)strlen(q.uri)==n);
    REQUIRE(strncmp(q.uri,"content://",10)==0);
    int before=grants(app);
    REQUIRE(before==0);
    REQUIRE(aui_android_tree_grant(app,q.uri,q.flags&3,1) && grants(app)==1);
    REQUIRE(aui_android_tree_grant(app,q.uri,q.flags&3,0) && grants(app)==before);
    LOG("PASS grant and release %s",q.uri);
    free(q.uri);
}
static void choose(ANativeActivity *app, int cancel) {
    AuiAndroidTree q={0};
    REQUIRE(aui_android_tree_open(app,3)==1);
    REQUIRE(aui_android_tree_open(app,1)==0);
    REQUIRE(aui_android_tree_result(app,&q)==AUI_TREE_PENDING);
    if(cancel) {
        REQUIRE(aui_android_tree_cancel(app)==1);
        REQUIRE(aui_android_tree_cancel(app)==0);
        REQUIRE(aui_android_tree_result(app,&q)==AUI_TREE_CANCELLED);
        LOG("PASS cancel and retire");
    }
}
intptr_t aui_android_event(void *activity,int event,void *payload,size_t size) {
    ANativeActivity *app=activity;
    Probe *p=aui_android_data(app);
    switch(event) {
    case AUI_ANDROID_CREATE:
        p=calloc(1,sizeof(*p)); REQUIRE(p);
        aui_android_set_data(app,p);
        REQUIRE(aui_android_tree_open(app,0)==-1);
        REQUIRE(!aui_android_tree_grant(app,"file:///tmp",1,1));
        REQUIRE(!aui_android_tree_grant(app,"content://example.org/item",1,1));
        break;
    case AUI_ANDROID_RESUME: result(app); break;
    case AUI_ANDROID_FOCUS:
        if(!p->done) {verify(app,p); p->done=1;}
        break;
    case AUI_ANDROID_DRAW: {
        const AuiSurface *s=payload;
        for(int y=0;y<s->height;y++) for(int x=0;x<s->width;x++)
            s->pixels[y*s->stride+x]=(x>50 && x<650 && y>=100 && y<920 && (y-100)%120 <100) ?
                (p->activated?0xff448855:0xff3366cc) : 0xffefefef;
        break;
    }
    case AUI_ANDROID_ACCESS_ACTION: {
        AuiAndroidAction *a=payload;
        REQUIRE(size==16 && a->id+100==a->action);
        LOG("ACTION virtual=%d action=%d operation=%d",a->id,a->action,a->operation);
        p->actions++;
        if(p->done && a->operation==AUI_ACCESS_CLICK) {
            if(a->id==1) choose(app,0);
            if(a->id==2 && !p->edit) {
                p->edit=aui_android_ime_open(app,&controls[1].bounds,controls[1].value);
                REQUIRE(p->edit);
                LOG("PASS field activation");
            }
            if(a->id==8) {p->activated=!p->activated; LOG("PASS button activation");}
        }
        return AUI_ANDROID_HANDLED | (p->done?AUI_ANDROID_REDRAW:0);
    }
    case AUI_ANDROID_TOUCH: {
        AuiTouchEvent *t=payload;
        if(t->kind==AUI_TOUCH_UP) {
            if(t->y<210) choose(app,0);
            else if(t->y>950) choose(app,1);
        }
        return AUI_ANDROID_HANDLED;
    }
    case AUI_ANDROID_PAUSE:
        if(p->edit) {aui_android_ime_close(app,p->edit); p->edit=NULL;}
        break;
    case AUI_ANDROID_DESTROY:
        if(p->access) {
            ALooper_removeFd(ALooper_forThread(),p->timer);
            close(p->timer);
            REQUIRE(aui_android_access_close(app,p->access));
        }
        free(p);
        LOG("PASS destroy");
        break;
    }
    return 0;
}
