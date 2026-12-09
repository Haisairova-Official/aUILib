#define _GNU_SOURCE
#include "aui_portal.h"
#include <assert.h>
#include <dirent.h>
#include <limits.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* A 32-bit ABI argument may arrive with nonzero upper register bits. */
extern void *choose_file_with_upper_bits(const char *,const char *,int);
static uint64_t now(void){
    struct timespec ts;
    assert(!clock_gettime(CLOCK_MONOTONIC,&ts));
    return ts.tv_sec*1000000ull+ts.tv_nsec/1000;
}
static int descriptors(void){
    DIR *d=opendir("/proc/self/fd");assert(d);int n=0;
    while(readdir(d))n++;
    closedir(d);return n;
}
static int pump(void *p,int limit){
    AuiPortalWait w;
    int status=aui_portal_poll(p,&w);
    if(status!=0)return status;
    assert(w.fd>=0);
    struct pollfd fd={w.fd,(short)w.events,0};
    uint64_t t=now();
    if(w.deadline_us<=t)limit=0;
    else if(w.deadline_us-t<(uint64_t)limit*1000)limit=(int)((w.deadline_us-t+999)/1000);
    assert(poll(&fd,1,limit)>=0);
    return 0;
}
static void check(void *p,int expected,int has_uri){
    assert(p);
    int status=0;
    uint64_t deadline=now()+4000000;
    while(!status && now()<deadline)status=pump(p,200);
    if(status!=expected)fprintf(stderr,"expected %d got %d\n",expected,status);
    assert(status==expected);
    assert(aui_portal_poll(p,&(AuiPortalWait){0})==expected);
    if(has_uri)assert(aui_portal_uri(p) && !strcmp(aui_portal_uri(p),"file:///tmp/茶%20绘/资料"));
    else assert(!aui_portal_uri(p));
    aui_portal_free(p);
}
int main(int argc,char **argv){
    assert(argc==2);
    setbuf(stdout,NULL);
    assert(!aui_portal_choose("wayland:","bad",0));
    assert(!aui_portal_choose("x11:ffz","bad",0));
    assert(!aui_portal_open_uri("???","bad"));
    assert(!aui_portal_choose(NULL,"file",0));
    assert(!aui_portal_choose("",NULL,0));
    assert(!aui_portal_choose("","",0));
    assert(aui_portal_poll(NULL,NULL)==-1 && !aui_portal_uri(NULL));
    aui_portal_free(NULL);
    if(!strcmp(argv[1],"noservice")){
        check(aui_portal_choose("","absent",0),-1,0);
        puts("missing service PASS");return 0;
    }
    if(!strcmp(argv[1],"nolib")){
        assert(!aui_portal_choose("","library missing",0));
        puts("missing sd-bus library, application still runs PASS");return 0;
    }
    int baseline=descriptors();
    check(aui_portal_choose("wayland:~parent-你好","打开目录",1),1,1);
    puts("directory, Chinese URI, parent PASS");
    check(choose_file_with_upper_bits("x11:12aB","legacy",0),1,1);
    check(aui_portal_open_uri("","https://example.invalid/中文"),1,0);
    check(aui_portal_choose("","cancel",0),2,0);
    check(aui_portal_choose("","error",0),-1,0);
    check(aui_portal_choose("","empty",0),-1,0);
    puts("alternative handle, X11, OpenURI, cancellation and failure PASS");
    check(aui_portal_choose("","early",0),1,1);
    check(aui_portal_choose("","legacy-early",0),1,1);
    check(aui_portal_choose("","later",0),1,1);
    void *pending=aui_portal_choose("","hold",0);assert(pending);
    uint64_t until=now()+3000000;
    while(access("held",F_OK) && now()<until)assert(pump(pending,10)==0);
    assert(!access("held",F_OK));
    aui_portal_free(pending);
    until=now()+2000000;
    while(access("closed",F_OK) && now()<until)usleep(1000);
    assert(!access("closed",F_OK));
    puts("early and late responses, window teardown, Close PASS");
    for(int i=0;i<12;i++)check(aui_portal_choose("","early",0),1,1);
    check(aui_portal_choose("","vanish",0),-1,0);
    assert(descriptors()==baseline);
    puts("service loss and FD baseline PASS");
}
