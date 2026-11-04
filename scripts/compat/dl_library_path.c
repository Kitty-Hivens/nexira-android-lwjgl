/*
 * The newer dyncall call that LWJGL before 3.3 binds and its Android branch does not have: the path of a loaded library.
 * Answers with the number of bytes it wrote including the terminator, 0 when the library is not found or does not fit.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <link.h>
#include <string.h>

struct search {
    void *handle;
    char *out;
    int size;
    int written;
};

static int look_at(struct dl_phdr_info *info, size_t info_size, void *data) {
    (void)info_size;
    struct search *search = data;
    if (info->dlpi_name == NULL || info->dlpi_name[0] == '\0') return 0;
    void *handle = dlopen(info->dlpi_name, RTLD_LAZY | RTLD_NOLOAD);
    if (handle == NULL) return 0;
    dlclose(handle);
    if (handle != search->handle) return 0;
    size_t length = strlen(info->dlpi_name) + 1;
    if (length > (size_t)search->size) return 1;
    memcpy(search->out, info->dlpi_name, length);
    search->written = (int)length;
    return 1;
}

int dlGetLibraryPath(void *lib, char *out, int size) {
    struct search search = { lib, out, size, 0 };
    dl_iterate_phdr(look_at, &search);
    return search.written;
}
