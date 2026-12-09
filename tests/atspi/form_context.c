/* Native / QEMU ABI check for the optional borrowed GMainContext. */
#include "aui_atspi.h"
#include <assert.h>
#include <glib.h>
#include <stdio.h>

int main(int argc,char **argv){
    assert(argc==2 && !aui_atspi_context(NULL));
    AuiSemantic label={.id=1,.role=AUI_ROLE_LABEL,.name="目录"};
    void *bridge=aui_atspi_open("Context probe",argv[1],&label,1,NULL,NULL);
    assert(bridge);
    GMainContext *ctx=aui_atspi_context(bridge);
    assert(ctx && ctx!=g_main_context_default() && g_main_context_acquire(ctx));
    while(aui_atspi_dispatch(bridge,0)>0){}
    GPollFD fds[16];
    gint priority,timeout;
    g_main_context_prepare(ctx,&priority);
    int n=g_main_context_query(ctx,priority,&timeout,fds,16);
    assert(n>0 && n<=16);
    g_main_context_wakeup(ctx);
    assert(g_poll(fds,n,1500)>0);
    assert(aui_atspi_dispatch(bridge,0)>=0);
    g_main_context_release(ctx);
    aui_atspi_close(bridge);
    puts("Borrowed context, descriptor wake and close passed");
    return 0;
}
