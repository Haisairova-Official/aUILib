/* Native/QEMU fixture only. The bridge itself is entirely assembly. */
#include "aui_atspi.h"
#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char text[256] = "茶A🙂";
static AuiSemantic nodes[] = {
    {11,0,AUI_ROLE_FIELD,0,{32,40,200,30},"路径",text,10,8,3,0},
    {12,0,AUI_ROLE_BUTTON,0,{32,90,120,36},"开始",NULL,20,0,0,0},
    {13,0,AUI_ROLE_PROGRESS,0,{32,140,280,8},"进度","25%",0,0,0,250},
    {14,0,AUI_ROLE_FIELD,AUI_SEM_PROTECTED,{32,180,100,40},"密码",(char *)1,0,50,44,0},
    {15,0,AUI_ROLE_TOGGLE,AUI_SEM_DISABLED,{32,230,100,40},"禁用",NULL,0,0,0,0},
    {24,0,AUI_ROLE_LIST,0,{10,10,300,300},"文件",NULL,0,0,0,0},
    {26,24,AUI_ROLE_ITEM,0,{13,15,150,40},"甲",NULL,0,0,0,0},
    {27,24,AUI_ROLE_ITEM,0,{13,55,150,40},"乙",NULL,0,0,0,0}
};
static void *bridge;
static int quit;
static int fd_count(void) {
    DIR *dir=opendir("/proc/self/fd");
    assert(dir);
    int count=0;
    while (readdir(dir)) count++;
    closedir(dir);
    return count;
}
static int handle(void *data, int id, const AuiMessage *msg) {
    assert(data == nodes);
    assert(id==11 || id==12);
    AuiSemantic *n = nodes+(id-11);
    assert(n->action==msg->value);
    switch (msg->type) {
    case AUI_ATSPI_FOCUS:
        for (int i=0; i<2; i++) {
            if (nodes[i].id!=id) {
                nodes[i].flags &= ~AUI_SEM_FOCUSED;
                assert(aui_atspi_update(bridge,nodes+i));
            }
        }
        n->flags |= AUI_SEM_FOCUSED;
        break;
    case AUI_ATSPI_ACTIVATE:
        assert(id==12);
        nodes[2].level=770;
        nodes[2].value="77%";
        assert(aui_atspi_update(bridge,nodes+2));
        break;
    case AUI_ATSPI_SET_TEXT:
        assert(id==11);
        if (strcmp(msg->text,"!stop")==0) { quit=1; return 1; }
        if (strlen(msg->text)>=sizeof(text)) return 0;
        strcpy(text,msg->text);
        n->caret=n->anchor=strlen(text);
        break;
    case AUI_ATSPI_SELECT:
        assert(id==11);
        n->anchor=msg->x; n->caret=msg->y;
        break;
    case AUI_ATSPI_DELETE:
    case AUI_ATSPI_INSERT: {
        assert(id==11);
        size_t len=strlen(text), add=msg->text?strlen(msg->text):0;
        assert(msg->x>=0 && msg->y>=msg->x && (size_t)msg->y<=len);
        if (len+add>=sizeof(text)) return 0;
        memmove(text+msg->x+add,text+msg->y,len-msg->y+1);
        if (add) memcpy(text+msg->x,msg->text,add);
        n->anchor=n->caret=msg->x+add;
        break;
    }
    default:
        return 0;
    }
    assert(aui_atspi_update(bridge,n));
    /* Redraw of identical data must not send a second notification. */
    return aui_atspi_update(bridge,n);
}
int main(int argc,char **argv) {
    const char *addr=argc>1?argv[1]:NULL;
    if (argc==3 && !strcmp(argv[2],"cycles")) {
        int before=0;
        for (int i=0;i<52;i++) {
            bridge=aui_atspi_open("cycles",addr,nodes,3,NULL,NULL);
            assert(bridge);
            aui_atspi_close(bridge);
            if (i==1) { usleep(50000); before=fd_count(); }
        }
        usleep(50000);
        int after=fd_count();
        printf("50 open / close cycles, process descriptors %d -> %d\n",before,after);
        fflush(stdout);
        assert(after<=before);
        return 0;
    }
    assert(!aui_atspi_name(NULL) && aui_atspi_dispatch(NULL,0)==-1);
    aui_atspi_close(NULL);
    AuiSemantic bad[2]={nodes[0],nodes[0]};
    assert(!aui_atspi_open("bad",addr,bad,2,NULL,NULL));
    bad[0].parent=88;
    assert(!aui_atspi_open("bad",addr,bad,1,NULL,NULL));
    assert(!aui_atspi_open("bad", "invalid",nodes,1,NULL,NULL));
    bridge=aui_atspi_open("aUILib AT-SPI",addr,nodes,sizeof(nodes)/sizeof(*nodes),handle,nodes);
    if (!bridge) { fprintf(stderr,"Could not embed in the private desktop\n"); return 2; }
    bad[0]=nodes[3];
    bad[0].flags=0;
    assert(!aui_atspi_update(bridge,bad));
    bad[0]=nodes[0];
    bad[0].value="\xff";
    assert(!aui_atspi_update(bridge,bad));
    puts(aui_atspi_name(bridge));
    fflush(stdout);
    if (argc==3 && !strcmp(argv[2],"disconnect")) {
        while (aui_atspi_dispatch(bridge,1)>=0) {}
        aui_atspi_close(bridge);
        return 0;
    }
    while (!quit) {
        if (aui_atspi_dispatch(bridge,0)<0) return 3;
        usleep(1000);
    }
    usleep(30000);
    aui_atspi_close(bridge);
    return 0;
}
