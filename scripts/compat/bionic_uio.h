/* bionic has preadv2 and pwritev2 from API 33. LWJGL only binds them, and a phone below that answers the way a kernel without them does. */
#pragma once
#include <errno.h>
#include <sys/types.h>
#include <sys/uio.h>

#if __ANDROID_API__ < 33
static inline ssize_t preadv2(int fd, const struct iovec *iov, int count, off_t offset, int flags) {
    (void)fd; (void)iov; (void)count; (void)offset; (void)flags;
    errno = ENOSYS;
    return -1;
}

static inline ssize_t pwritev2(int fd, const struct iovec *iov, int count, off_t offset, int flags) {
    (void)fd; (void)iov; (void)count; (void)offset; (void)flags;
    errno = ENOSYS;
    return -1;
}
#endif
