/* Linux example host only. A worker reads at most 128 directory entries.
 * It never receives a window or editable form state. */
#ifndef TEA_PREVIEW_H
#define TEA_PREVIEW_H
#include <glib.h>
#include "form.h"
#include "aui_wait.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

enum { PREVIEW_LIMIT=128 };
typedef struct {
    int progress, done, retry;
    char line[FORM_ROW];
} PreviewMessage;
typedef struct {
    GThread *thread;
    GAsyncQueue *queue;
    int wake;
    char input[FORM_PATH],output[FORM_PATH];
} Preview;

static void publish(Preview *job,int progress,int done,int retry,const char *text){
    PreviewMessage *m=g_new(PreviewMessage,1);
    m->progress=progress;m->done=done;m->retry=retry;
    g_strlcpy(m->line,text,sizeof m->line);
    const char *bad;
    if(!g_utf8_validate(m->line,-1,&bad))m->line[bad-m->line]=0;
    g_strdelimit(m->line,"\n\r\t",' ');
    g_async_queue_push(job->queue,m);
    if(done || !(progress%100))aui_wake_signal(job->wake);
}
static gpointer preview_scan(gpointer data){
    Preview *job=data;
    DIR *dir=opendir(job->input);
    if(!dir){
        publish(job,0,1,1,"无法读取源目录，请重新选择");return NULL;
    }
    if(!g_file_test(job->output,G_FILE_TEST_IS_DIR)){
        closedir(dir);
        publish(job,0,1,2,"输出目录不存在，请重新选择");return NULL;
    }
    publish(job,100,0,0,"正在预览源目录，最多列出 128 项");
    int count=0,more=0,failed=0;
    for(;;){
        errno=0;
        struct dirent *entry=readdir(dir);
        if(!entry){failed=errno;break;}
        if(!strcmp(entry->d_name,".") || !strcmp(entry->d_name,".."))continue;
        if(count==PREVIEW_LIMIT){more=1;break;}
        char *name=g_filename_display_name(entry->d_name);
        ++count;
        publish(job,100+count*800/PREVIEW_LIMIT,0,0,name);
        g_free(name);
    }
    closedir(dir);
    char result[FORM_ROW];
    snprintf(result,sizeof result,more?"已预览前 %d 项，未写入文件":"预览完成，共 %d 项，未写入文件",count);
    publish(job,failed?0:1000,1,failed?1:0,failed?"读取中断，请检查源目录":result);
    return NULL;
}
static void preview_start(Preview *job,Form *f){
    g_strlcpy(job->input,f->path[0].path,sizeof job->input);
    g_strlcpy(job->output,f->path[1].path,sizeof job->output);
    job->thread=g_thread_try_new("preview",preview_scan,job,NULL);
    if(!job->thread){
        form_update(f,0,"暂时无法启动预览，请重试",1);
        form_focus(f,1);
    }
}
static void preview_receive(Preview *job,Form *f,int trace){
    PreviewMessage *m;
    aui_wake_take(job->wake);
    while((m=g_async_queue_try_pop(job->queue))){
        if(m->done){g_thread_join(job->thread);job->thread=NULL;}
        form_update(f,m->progress,m->line,m->done);
        if(m->done)form_focus(f,m->retry?m->retry:1);
        if(trace)printf("PREVIEW progress=%d done=%d retry=%d [%s]\n",m->progress,m->done,m->retry,m->line);
        g_free(m);
    }
}
static void preview_close(Preview *job){
    if(job->thread)g_thread_join(job->thread);
    g_async_queue_unref(job->queue);
    aui_wake_close(job->wake);
}
#endif
