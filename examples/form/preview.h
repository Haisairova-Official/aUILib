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
    int refs;
    GAsyncQueue *queue;
    int wake;
    char input[FORM_PATH],output[FORM_PATH];
} PreviewScan;
typedef struct {
    PreviewScan *scan;
    int wake;
} Preview;

/* A blocked filesystem call may outlive the window. A scan owns its paths
 * and queue. The host and producer each drop one reference. The queue lock
 * also protects the borrowed eventfd, never held across directory I/O. */
static int preview_workers;
static void preview_release(PreviewScan *s){
    if(g_atomic_int_dec_and_test(&s->refs)){
        g_async_queue_unref(s->queue);
        g_free(s);
    }
}
static void preview_detach(Preview *job){
    PreviewScan *s=job->scan;
    if(!s)return;
    g_async_queue_lock(s->queue);
    g_atomic_int_set(&s->wake,-1);
    g_async_queue_unlock(s->queue);
    job->scan=NULL;
    preview_release(s);
}

static void publish(PreviewScan *job,int progress,int done,int retry,const char *text){
    PreviewMessage *m=g_new(PreviewMessage,1);
    m->progress=progress;m->done=done;m->retry=retry;
    g_strlcpy(m->line,text,sizeof m->line);
    const char *bad;
    if(!g_utf8_validate(m->line,-1,&bad))m->line[bad-m->line]=0;
    g_strdelimit(m->line,"\n\r\t",' ');
    g_async_queue_lock(job->queue);
    int fd=g_atomic_int_get(&job->wake);
    if(fd>=0){
        g_async_queue_push_unlocked(job->queue,m);
        if(done || !(progress%100))aui_wake_signal(fd);
    }else g_free(m);
    g_async_queue_unlock(job->queue);
}
static void preview_read(PreviewScan *job){
    DIR *dir=opendir(job->input);
    if(!dir){
        publish(job,0,1,1,"无法读取源目录，请重新选择");return;
    }
    if(g_atomic_int_get(&job->wake)<0){closedir(dir);return;}
    if(!g_file_test(job->output,G_FILE_TEST_IS_DIR)){
        closedir(dir);
        publish(job,0,1,2,"输出目录不存在，请重新选择");return;
    }
    publish(job,100,0,0,"正在预览源目录，最多列出 128 项");
    int count=0,more=0,failed=0;
    while(g_atomic_int_get(&job->wake)>=0){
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
}

static gpointer preview_scan(gpointer data){
    preview_read(data);
    preview_release(data);
    g_atomic_int_add(&preview_workers,-1);
    return NULL;
}
static void preview_start(Preview *job,Form *f){
    if(job->scan)return;
    /* Leave room for a retry while limiting stalled workers process-wide. */
    if(g_atomic_int_add(&preview_workers,1)<2){
        PreviewScan *s=g_new(PreviewScan,1);
        s->refs=2;s->wake=job->wake;
        s->queue=g_async_queue_new_full(g_free);
        g_strlcpy(s->input,f->path[0].path,sizeof s->input);
        g_strlcpy(s->output,f->path[1].path,sizeof s->output);
        GThread *thread=g_thread_try_new("preview",preview_scan,s,NULL);
        if(thread){
            job->scan=s;
            g_thread_unref(thread);
            return;
        }
        g_async_queue_unref(s->queue);
        g_free(s);
    }
    g_atomic_int_add(&preview_workers,-1);
    form_update(f,0,"暂时无法启动预览，请重试",1);
    form_focus(f,1);
}
static void preview_receive(Preview *job,Form *f,int trace){
    PreviewMessage *m;
    aui_wake_take(job->wake);
    while(job->scan && (m=g_async_queue_try_pop(job->scan->queue))){
        form_update(f,m->progress,m->line,m->done);
        if(m->done){
            preview_detach(job);
            form_focus(f,m->retry?m->retry:1);
        }
        if(trace)printf("PREVIEW progress=%d done=%d retry=%d [%s]\n",m->progress,m->done,m->retry,m->line);
        g_free(m);
    }
}
static void preview_cancel(Preview *job,Form *f){
    if(!job->scan)return;
    preview_detach(job);
    form_update(f,0,"预览已取消",1);
    form_focus(f,1);
}
static void preview_close(Preview *job){
    preview_detach(job);
    aui_wake_close(job->wake);
}
#endif
