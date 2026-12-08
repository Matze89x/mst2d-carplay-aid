#ifndef DCC_HOOK_MEM_H
#define DCC_HOOK_MEM_H

#include <stddef.h>
#include <stdint.h>

/* The memory calls the CarPlay hooks need, behind one table (beta.17).
 *
 * Why a table: (1) the host test plays the rules of the radio's QNX (no page both writable and executable, write permission on library
 * code refused, page replacement refused, an instruction-cache call that fails) and proves what the hook code does in each case; (2) every
 * call that fails reports its errno, which beta.16 could not: it only said "a hook could not be installed".
 *
 * The flags are booleans on purpose: the numeric PROT_ and MAP_ values of the QNX headers differ from the host's. */

#define DCC_HOOK_PAGE 0x1000u

struct dcc_mem_ops {
    /* Private anonymous memory, readable and, if writable != 0, writable. fixed != 0: exactly at `at` (replaces what is there).
     * NULL on failure. */
    void *(*map_anon)(void *at, size_t length, int writable, int fixed);
    /* New protection of whole pages. Readable always. 0 = done. */
    int (*protect)(void *address, size_t length, int writable, int executable);
    /* Makes written instructions visible to instruction fetch. The range may be any bytes; the implementation rounds to pages. 0 = done. */
    int (*sync_icache)(void *address, size_t length);
    int (*unmap)(void *address, size_t length);
    /* errno of the call that failed last. */
    int (*last_error)(void);
};

/* The table of the radio: mmap, mprotect, msync, munmap, errno (src/runtime_hook.c). */
const struct dcc_mem_ops *dcc_qnx_mem_ops(void);

#endif
