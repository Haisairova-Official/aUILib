/* Host fault injection only. Link the real form, GLib queues and wlwake. */
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum { OPEN_GATE, READ_GATE };
static GMutex lock;
static GCond cond;
static int waiting[2], resumed[2], fail_thread;
static _Thread_local int read_fault;

static void block_at(int gate) {
    g_mutex_lock(&lock);
    waiting[gate] = 1;
    g_cond_broadcast(&cond);
    while (!resumed[gate]) g_cond_wait(&cond,&lock);
    waiting[gate] = resumed[gate] = 0;
    g_mutex_unlock(&lock);
}

static void wait_blocked(int gate) {
    gint64 deadline = g_get_monotonic_time() + 5*G_TIME_SPAN_SECOND;
    g_mutex_lock(&lock);
    while (!waiting[gate]) assert(g_cond_wait_until(&cond,&lock,deadline));
    g_mutex_unlock(&lock);
}

static void release(int gate) {
    g_mutex_lock(&lock);
    assert(waiting[gate]);
    resumed[gate] = 1;
    g_cond_broadcast(&cond);
    g_mutex_unlock(&lock);
}

static DIR *test_open(const char *path) {
    if (!strcmp(path,"hold-open")) {
        /* A late failure tries to publish even after a cancelled open. */
        block_at(OPEN_GATE);
        errno = EIO;
        return NULL;
    }
    read_fault = !strcmp(path,"hold-read") ? 1 : !strcmp(path,"bad-read") ? 2 : 0;
    return opendir(path);
}

static struct dirent *test_read(DIR *dir) {
    int mode = read_fault;
    read_fault = 0;
    if (mode == 1) block_at(READ_GATE);
    if (mode == 2) {
        errno = EIO;
        return NULL;
    }
    return readdir(dir);
}

static GThread *test_thread(const char *name,GThreadFunc fn,gpointer arg,GError **error) {
    if (fail_thread) return NULL;
    return g_thread_try_new(name,fn,arg,error);
}

#define opendir test_open
#define readdir test_read
#define g_thread_try_new test_thread
#include "preview.h"
#undef g_thread_try_new
#undef readdir
#undef opendir

static int descriptors(void) {
    DIR *dir = opendir("/proc/self/fd");
    assert(dir);
    int n = 0;
    struct dirent *entry;
    while ((entry = readdir(dir))) if (entry->d_name[0] != '.') ++n;
    assert(!closedir(dir));
    return n-1; /* The enumeration opened one fd. */
}

static void workers(int count) {
    gint64 until = g_get_monotonic_time() + 5*G_TIME_SPAN_SECOND;
    while (g_atomic_int_get(&preview_workers) != count) {
        assert(g_get_monotonic_time() < until);
        g_usleep(500);
    }
}

static void start(Preview *job,Form *f,const char *src,const char *output) {
    assert(!f->busy);
    assert(form_replace(f,1,src) && form_replace(f,2,output));
    assert(form_begin(f) && f->busy);
    preview_start(job,f);
}

static void finish(Preview *job,Form *f) {
    gint64 until = g_get_monotonic_time() + 5*G_TIME_SPAN_SECOND;
    while (f->busy) {
        struct pollfd fd = {job->wake,POLLIN,0};
        int ms = (int)((until-g_get_monotonic_time()) / 1000);
        assert(ms > 0);
        int ready = poll(&fd,1,ms);
        if (ready < 0 && errno == EINTR) continue;
        assert(ready == 1 && fd.revents == POLLIN);
        preview_receive(job,f,0);
    }
}

static void success(Preview *job,Form *f) {
    start(job,f,"中文 source","output");
    finish(job,f);
    assert(f->progress == 1000 && f->focus == 1 && strstr(f->status,"共 2 项"));
}

static gint64 cancel(Preview *job,Form *f) {
    gint64 t = g_get_monotonic_time();
    preview_cancel(job,f);
    gint64 delay = g_get_monotonic_time()-t;
    assert(delay < 500000 && !f->busy && f->focus == 1 && f->progress == 0);
    return delay;
}

static void retry(Preview *job,Form *f) {
    start(job,f,"hold-open","output");
    wait_blocked(OPEN_GATE);
    /* A second real eventfd models an independent UI event source. */
    int input = aui_wake_open();
    assert(input >= 0 && aui_wake_signal(input) == 1);
    struct pollfd events[] = {{job->wake,POLLIN,0},{input,POLLIN,0}};
    assert(poll(events,2,100) == 1 && events[1].revents == POLLIN);
    assert(aui_wake_take(input) == 1 && aui_wake_close(input) == 0);
    assert(form_layout(f,640,520,4) && f->width == 640 && f->busy);
    gint64 delay = cancel(job,f);
    success(job,f); /* The cancelled open is still blocked. */
    workers(1);

    /* Release the first job while a newer scan is live. Ignoring updates
     * when !busy alone would not protect this active form. */
    start(job,f,"hold-read","output");
    wait_blocked(READ_GATE);
    preview_receive(job,f,0);
    assert(f->busy && f->progress == 100);
    Form snapshot = *f;
    release(OPEN_GATE);
    workers(1);
    assert(aui_wake_take(job->wake) == 0);
    preview_receive(job,f,0);
    assert(!memcmp(f,&snapshot,sizeof *f));
    release(READ_GATE);
    finish(job,f);
    workers(0);
    assert(f->progress == 1000 && strstr(f->status,"共 1 项"));
    printf("blocked open: responsive, cancel %lld us, retry and late result PASS\n",
           (long long)delay);
}

static void bounds_and_faults(Preview *job,Form *f) {
    start(job,f,"hold-read","output");
    wait_blocked(READ_GATE);
    /* Leave the progress notification queued across cancellation. */
    cancel(job,f);
    start(job,f,"hold-open","output");
    wait_blocked(OPEN_GATE);
    cancel(job,f);
    workers(2);
    start(job,f,"中文 source","output");
    assert(!f->busy && !f->progress && f->focus == 1 && g_atomic_int_get(&preview_workers)==2);
    release(OPEN_GATE);
    release(READ_GATE);
    workers(0);
    success(job,f);
    workers(0);

    fail_thread = 1;
    start(job,f,"中文 source","output");
    fail_thread = 0;
    assert(!f->busy && !f->progress && !g_atomic_int_get(&preview_workers));
    const char *src[] = {"missing","bad-read","中文 source"};
    for (int i = 0; i < 3; ++i) {
        start(job,f,src[i],i == 2 ? "missing" : "output");
        finish(job,f);
        workers(0);
        assert(!f->progress && f->focus == (i == 2 ? 2 : 1));
        success(job,f);
        workers(0);
    }
    puts("worker limit, thread failure, open/read/output faults and recovery PASS");
}

static void close_blocked(int exit_blocked) {
    int before = descriptors();
    Preview *job = g_new0(Preview,1);
    Form *f = g_new(Form,1);
    int old = job->wake = aui_wake_open();
    assert(old >= 0 && form_init(f));
    start(job,f,"hold-read","output");
    wait_blocked(READ_GATE);
    gint64 t = g_get_monotonic_time();
    preview_close(job);
    gint64 delay = g_get_monotonic_time()-t;
    assert(delay < 500000);
    g_free(f);
    g_free(job);
    assert(fcntl(old,F_GETFD) < 0 && errno == EBADF);
    if (exit_blocked) {
        assert(g_atomic_int_get(&preview_workers) == 1);
        printf("exit with readdir still blocked: close %lld us PASS\n",(long long)delay);
        return;
    }
    int fd = aui_wake_open();
    assert(fd >= 0);
    if (fd != old) {
        assert(dup2(fd,old) == old);
        assert(aui_wake_close(fd) == 0);
    }
    assert(aui_wake_take(old) == 0);
    release(READ_GATE);
    workers(0);
    assert(aui_wake_take(old) == 0 && aui_wake_close(old) == 0);
    assert(descriptors() == before);
    printf("close %lld us, late worker cannot signal recycled eventfd PASS\n",
           (long long)delay);
}

int main(int argc,char **argv) {
    if (argc == 2 && !strcmp(argv[1],"--exit-blocked")) {
        close_blocked(1);
        return 0;
    }
    int baseline = descriptors();
    Form f;
    Preview job = {.wake=aui_wake_open()};
    assert(job.wake >= 0 && form_init(&f));
    retry(&job,&f);
    bounds_and_faults(&job,&f);
    for (int i = 0; i < 200; ++i) {
        success(&job,&f);
        workers(0);
        assert(descriptors() == baseline+1);
    }
    preview_close(&job);
    assert(descriptors() == baseline);
    printf("200 successive scans: fd count %d -> %d PASS\n",baseline,descriptors());
    close_blocked(0);
    return 0;
}
