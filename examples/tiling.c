/* Linux compositor-specific floating/tiling actions. Never dispatch to focus.
 * Only the short-lived helpers are external. No shell or jq is involved. */
#define _GNU_SOURCE
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { NIRI=1, HYPR=2, OUTPUT_LIMIT=1024*1024 };
static int backend(void) {
    const char *n=getenv("NIRI_SOCKET"), *h=getenv("HYPRLAND_INSTANCE_SIGNATURE");
    /* A nested compositor can inherit its parent's IPC variables. The
     * exact PID plus app ID check must still pass before any dispatch. */
    if(n && *n && h && *h) {
        const char *desktop=getenv("XDG_CURRENT_DESKTOP");
        if(desktop && strcasestr(desktop,"Hyprland")) return HYPR;
        if(desktop && strcasestr(desktop,"niri")) return NIRI;
        return 0;
    }
    return n && *n ? NIRI : h && *h ? HYPR : 0;
}

int tiling_supported(void) {
    int wm=backend();
    const char *path=getenv("PATH");
    if(!wm || !path) return 0;
    const char *cmd=wm==NIRI?"niri":"hyprctl";
    while(*path) {
        size_t len=strcspn(path,":");
        char name[PATH_MAX];
        if(len && len+1+strlen(cmd)<sizeof name) {
            snprintf(name,sizeof name,"%.*s/%s",(int)len,path,cmd);
            if(!access(name,X_OK)) return 1;
        }
        path+=len;
        if(*path) ++path;
    }
    return 0;
}

static long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec*1000L+t.tv_nsec/1000000;
}

/* One deadline for lookup and dispatch. A helper that closes stdout before
 * exiting, or fills the pipe, must not leave the UI waiting indefinitely. */
static int command(char *const argv[],char *out,size_t capacity,long end) {
    int fds[2],status=0,eof=0;
    pid_t pid;
    size_t n=0;
    if(now_ms()>=end || pipe2(fds,O_CLOEXEC)) return 0;
    posix_spawn_file_actions_t actions;
    if(posix_spawn_file_actions_init(&actions)) {
        close(fds[0]); close(fds[1]); return 0;
    }
    int error=posix_spawn_file_actions_adddup2(&actions,fds[1],STDOUT_FILENO) ||
        posix_spawn_file_actions_addopen(&actions,STDIN_FILENO,"/dev/null",O_RDONLY,0) ||
        posix_spawn_file_actions_addopen(&actions,STDERR_FILENO,"/dev/null",O_WRONLY,0) ||
        posix_spawnp(&pid,argv[0],&actions,NULL,argv,environ);
    posix_spawn_file_actions_destroy(&actions);
    close(fds[1]);
    if(error) { close(fds[0]); return 0; }
    for(;;) {
        int left=(int)(end-now_ms());
        if(left<=0) break;
        if(eof) {
            pid_t got=waitpid(pid,&status,WNOHANG);
            if(got==pid) {
                close(fds[0]);
                if(!WIFEXITED(status) || WEXITSTATUS(status) || memchr(out,0,n)) return 0;
                while(n && isspace((unsigned char)out[n-1])) --n;
                out[n]=0;
                return 1;
            }
            if(got<0 && errno!=EINTR) { close(fds[0]); return 0; }
            poll(NULL,0,left<2?left:2);
            continue;
        }
        struct pollfd p={fds[0],POLLIN,0};
        int rc=poll(&p,1,left);
        if(rc<0 && errno==EINTR) continue;
        if(rc<=0 || n+1>=capacity) break;
        ssize_t count=read(fds[0],out+n,capacity-n-1);
        if(count<0 && errno==EINTR) continue;
        if(count<0) break;
        eof=!count;
        n+=(size_t)count;
    }
    close(fds[0]);
    kill(pid,SIGKILL);
    while(waitpid(pid,NULL,0)<0 && errno==EINTR) {}
    return 0;
}

static const char *space(const char *p) { return p+strspn(p," \r\n\t"); }
static const char *quoted(const char *p) {
    if(*p!='"') return NULL;
    for(++p;*p;++p) {
        if(*p=='"') return p+1;
        if(*p=='\\') { if(!*++p) return NULL; }
        if((unsigned char)*p<32) return NULL;
    }
    return NULL;
}

/* Walk one JSON value while skipping escaped titles and nested properties
 * such as workspace.id. Only top-level keys of a client record are eligible. */
static const char *value_end(const char *p,int depth) {
    if(depth>24) return NULL;
    if(*p=='"') return quoted(p);
    if(*p=='[' || *p=='{') {
        int object=*p=='{';
        char end=object?'}':']';
        p=space(p+1);
        if(*p==end) return p+1;
        for(;;) {
            if(object) {
                p=quoted(p);
                if(!p || *(p=space(p))!=':') return NULL;
                p=space(p+1);
            }
            p=value_end(p,depth+1);
            if(!p) return NULL;
            p=space(p);
            if(*p==end) return p+1;
            if(*p!=',') return NULL;
            p=space(p+1);
        }
    }
    size_t n=strcspn(p," \r\n\t,]}");
    return n?p+n:NULL;
}
static int equal(const char *start,const char *end,const char *s) {
    return (size_t)(end-start)==strlen(s) && !memcmp(start,s,strlen(s));
}

static int target(const char *json,int wm,char id[24]) {
    char pid[24];
    snprintf(pid,sizeof pid,"%ld",(long)getpid());
    const char *p=space(json);
    int found=0;
    if(*p!='[') return 0;
    p=space(p+1);
    while(*p=='{') {
        int match_pid=0,match_app=0;
        const char *token=NULL,*stop=NULL;
        p=space(p+1);
        while(*p!='}') {
            const char *key=p,*e=quoted(p);
            if(!e || *(p=space(e))!=':') return 0;
            const char *v=space(p+1),*q=value_end(v,0);
            if(!q) return 0;
            if(equal(key,e,"\"pid\"")) match_pid=equal(v,q,pid);
            if(equal(key,e,wm==NIRI?"\"app_id\"":"\"class\""))
                match_app=equal(v,q,"\"io.azklib.aUILib\"");
            if(equal(key,e,wm==NIRI?"\"id\"":"\"address\"")) {token=v;stop=q;}
            p=space(q);
            if(*p=='}') break;
            if(*p!=',') return 0;
            p=space(p+1);
        }
        if(match_pid && match_app) {
            if(found || !token) return 0;
            if(wm==HYPR) {
                if(stop-token<5 || token[0]!='"' || token[1]!='0' || token[2]!='x' || stop[-1]!='"') return 0;
                ++token; --stop;
            }
            size_t n=(size_t)(stop-token);
            if(n>(wm==NIRI?20u:18u)) return 0;
            for(size_t i=wm==HYPR?2:0;i<n;i++)
                if(wm==HYPR?!isxdigit((unsigned char)token[i]):!isdigit((unsigned char)token[i])) return 0;
            memcpy(id,token,n);
            id[n]=0;
            /* Avoid a C23 strtoull dependency and reject an overflowing ID. */
            if(wm==NIRI && n==20 && strcmp(id,"18446744073709551615")>0) return 0;
            if(wm==HYPR && id[2+strspn(id+2,"0")]==0) return 0;
            found=1;
        }
        p=space(p+1);
        if(*p==']') break;
        if(*p!=',') return 0;
        p=space(p+1);
    }
    return found && *p==']' && !*space(p+1);
}

int tiling_toggle(void) {
    int wm=backend();
    if(!wm) return 0;
    long end=now_ms()+650;
    char id[24],reply[1024];
    char *json=malloc(OUTPUT_LIMIT);
    if(!json) return 0;
    char *nquery[]={"niri","msg","--json","windows",NULL};
    char *hquery[]={"hyprctl","-j","clients",NULL};
    int found=command(wm==NIRI?nquery:hquery,json,OUTPUT_LIMIT,end) && target(json,wm,id);
    free(json);
    if(!found) return 0;
    if(wm==NIRI) {
        char *action[]={"niri","msg","action","toggle-window-floating","--id",id,NULL};
        return command(action,reply,sizeof reply,end);
    }
    /* Hyprland's dispatcher dialect depends on the running config manager.
     * Only hex digits from a validated address reach the Lua expression.
     * Retry ONLY a known unsupported dispatcher, never a timeout or failure. */
    char expr[128],selector[48];
    snprintf(selector,sizeof selector,"address:%s",id);
    snprintf(expr,sizeof expr,"hl.dsp.window.float({window=\"%s\",action=\"toggle\"})",selector);
    char *lua[]={"hyprctl","dispatch",expr,NULL};
    if(!command(lua,reply,sizeof reply,end)) return 0;
    if(!strcmp(reply,"Invalid dispatcher")) {
        char *legacy[]={"hyprctl","dispatch","togglefloating",selector,NULL};
        if(!command(legacy,reply,sizeof reply,end)) return 0;
    }
    return !strcmp(reply,"ok");
}
