#include <errno.h>
#include <unistd.h>

extern "C" {
#if defined(__ANDROID_VENDOR__)
// Legacy Qualcomm clients close DMA-BUF descriptors through this ION entry point.
int ion_close(int fd) {
    int ret = close(fd);
    return ret < 0 ? -errno : ret;
}
#endif
}
