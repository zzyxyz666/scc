#include <scc_core.h>
#include <scc_path.h>

#ifdef _WIN32
#define SCC_PATH_SEP_A '\\'
#define SCC_PATH_SEP_B '/'
#define SCC_IS_DRIVE_LETTER(c)                                                 \
    (((c) >= 'a' && (c) <= 'z') || ((c) >= 'A' && (c) <= 'Z'))
#else
#define SCC_PATH_SEP_A '/'
#define SCC_PATH_SEP_B '/' /* no alternative separator on non-Windows */
#endif

int scc_path_is_absolute(const char *path) {
    if (path == nullptr || path[0] == '\0')
        return 0;

    /* Unix absolute: /path */
    if (path[0] == '/')
        return 1;

#ifdef _WIN32
    /* Windows absolute: C:\path or \path */
    if (path[0] == '\\')
        return 1;
    if (SCC_IS_DRIVE_LETTER(path[0]) && path[1] == ':')
        return 1;
#endif

    return 0;
}

int scc_path_has_dotdot(const char *path) {
    if (path == nullptr)
        return 0;

    const char *p = path;
    while (*p) {
        /* Look for '.' followed by '.' */
        if (p[0] == '.' && p[1] == '.') {
            char next = p[2];
            /* ".." at end of string or followed by a separator */
            if (next == '\0' || next == SCC_PATH_SEP_A || next == SCC_PATH_SEP_B) {
                /* Must also check that this ".." is at start or preceded by a separator */
                if (p == path ||
                    p[-1] == SCC_PATH_SEP_A || p[-1] == SCC_PATH_SEP_B) {
                    return 1;
                }
            }
        }
        p++;
    }
    return 0;
}

int scc_path_check_include_safe(const char *path) {
    if (path == nullptr || path[0] == '\0')
        return -1;

    if (scc_path_is_absolute(path))
        return -1;

    if (scc_path_has_dotdot(path))
        return -1;

    return 0;
}
