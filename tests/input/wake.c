/* Linux test only. No Wayland display or window is involved. */
#include "aui_wait.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <sys/eventfd.h>
#include <unistd.h>

#ifdef INJECT_EINTR
/* Interrupt the first two operations. For close, simulate the Linux case
 * where the fd number already belongs to an unrelated object on return. */
int __real_eventfd_read(int, eventfd_t *);
int __real_eventfd_write(int, eventfd_t);
int __real_close(int);
static int victim = -1, reads, writes, closes;
int __wrap_eventfd_read(int fd, eventfd_t *value) {
    if (fd == victim && ++reads <= 2) {
        errno = EINTR;
        return -1;
    }
    return __real_eventfd_read(fd, value);
}
int __wrap_eventfd_write(int fd, eventfd_t value) {
    if (fd == victim && ++writes <= 2) {
        errno = EINTR;
        return -1;
    }
    return __real_eventfd_write(fd, value);
}
int __wrap_close(int fd) {
    if (fd != victim) return __real_close(fd);
    assert(++closes == 1 && __real_close(fd) == 0);
    assert(eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK) == fd);
    errno = EINTR;
    return -1;
}
static void interrupted(void) {
    victim = aui_wake_open();
    assert(victim >= 0);
    assert(aui_wake_signal(victim) == 1 && writes == 3);
    assert(aui_wake_take(victim) == 1 && reads == 3);
    assert(aui_wake_close(victim) == -1 && errno == EINTR && closes == 1);
    assert(fcntl(victim, F_GETFD) == FD_CLOEXEC);
    assert(__real_close(victim) == 0);
}
#else
enum { THREADS = 4, COUNT = 1024 };
static void *worker(void *p) {
    int fd = *(int *)p;
    for (int i = 0; i < COUNT; ++i) assert(aui_wake_signal(fd) == 1);
    return NULL;
}
static void real_fds(void) {
    int fd = aui_wake_open();
    assert(fd >= 0);
    assert(fcntl(fd, F_GETFD) == FD_CLOEXEC);
    int flags = fcntl(fd, F_GETFL);
    assert(flags >= 0 && (flags & O_NONBLOCK));
    assert(aui_wake_take(fd) == 0);
    struct pollfd p = {fd, POLLIN, 0};
    assert(poll(&p, 1, 0) == 0);
    pthread_t threads[THREADS];
    for (int i = 0; i < THREADS; ++i)
        assert(pthread_create(&threads[i], NULL, worker, &fd) == 0);
    assert(poll(&p, 1, 3000) == 1 && p.revents == POLLIN);
    for (int i = 0; i < THREADS; ++i) assert(!pthread_join(threads[i], NULL));
    eventfd_t total;
    assert(!eventfd_read(fd, &total) && total == COUNT * THREADS);
    assert(aui_wake_signal(fd) == 1 && aui_wake_signal(fd) == 1);
    assert(aui_wake_take(fd) == 1 && aui_wake_take(fd) == 0);
    assert(!eventfd_write(fd, UINT64_MAX - 1));
    assert(aui_wake_signal(fd) == 0);
    assert(aui_wake_take(fd) == 1);
    assert(poll(&p, 1, 0) == 0);
    assert(aui_wake_close(fd) == 0);
    assert(fcntl(fd, F_GETFD) == -1 && errno == EBADF);
    assert(aui_wake_take(-1) == -1 && aui_wake_signal(-1) == -1);
    assert(aui_wake_close(-1) == -1);
}
#endif

int main(void) {
#ifdef INJECT_EINTR
    interrupted();
    puts("wake: EINTR retries and fd reuse after close OK");
#else
    real_fds();
    puts("wake: poll, 4096 worker signals, saturation, drain, fd ownership OK");
#endif
    return 0;
}
