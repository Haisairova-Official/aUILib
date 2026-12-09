/* Test process only. Linux-user QEMU may return ERANGE on SO_PEERGROUPS
 * forever, without updating the buffer length, while sd-bus reads optional
 * peer metadata. Exercise libsystemd's older-kernel fallback only for that
 * query. Never link this fixture into an application or aUILib. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <sys/socket.h>
int getsockopt(int fd,int level,int opt,void *value,socklen_t *len){
    if(level==SOL_SOCKET && opt==SO_PEERGROUPS){errno=ENOPROTOOPT;return -1;}
    __typeof__(&getsockopt) next=dlsym(RTLD_NEXT,"getsockopt");
    return next(fd,level,opt,value,len);
}
