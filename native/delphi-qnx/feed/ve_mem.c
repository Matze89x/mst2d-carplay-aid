/* Memory for the decoder. FFmpeg asks the C library for aligned blocks (posix_memalign). The aligned allocation of the radio's C library (QNX 6.5) is
 * reported to hand out blocks a few bytes shorter than asked for, which damages the heap and shows up minutes later as a crash in free(); see
 * docs/VERGLEICH_AANAV.md. So the decoder's three memory calls (posix_memalign, free, realloc; renamed in feed/build_decoder.sh) end here and use
 * only the plain malloc()/free() of the radio. Every block gets 64-byte alignment, a small head in front (the real address, the size, two marks) and
 * spare room behind it. A pointer that does not carry the marks is handed to the C library unchanged. */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define DCC_MEM_ALIGN 64u
#define DCC_MEM_SPARE 64u
#define DCC_MEM_MARK_A 0x6d656d41u
#define DCC_MEM_MARK_B 0x32754564u
#define DCC_MEM_LIMIT ((size_t)0x7fff0000u)

struct dcc_mem_head { void *real; size_t size; uint32_t mark_a, mark_b; };

static struct dcc_mem_head *head_of(void *p)
{
    struct dcc_mem_head *h;
    if (!p || ((uintptr_t)p & (DCC_MEM_ALIGN - 1u))) return NULL;
    h = (struct dcc_mem_head *)p - 1;
    return h->mark_a == DCC_MEM_MARK_A && h->mark_b == DCC_MEM_MARK_B ? h : NULL;
}

static void *block(size_t size)
{
    struct dcc_mem_head *h;
    unsigned char *real;
    uintptr_t at;
    if (size > DCC_MEM_LIMIT) return NULL;
    real = malloc(size + sizeof *h + DCC_MEM_ALIGN + DCC_MEM_SPARE);
    if (!real) return NULL;
    at = ((uintptr_t)real + sizeof *h + DCC_MEM_ALIGN - 1u) & ~(uintptr_t)(DCC_MEM_ALIGN - 1u);
    h = (struct dcc_mem_head *)at - 1;
    h->real = real; h->size = size; h->mark_a = DCC_MEM_MARK_A; h->mark_b = DCC_MEM_MARK_B;
    return (void *)at;
}

int dcc_ff_posix_memalign(void **out, size_t alignment, size_t size)
{
    void *p;
    if (!out || alignment > DCC_MEM_ALIGN || (alignment & (alignment - 1u))) return 22;   /* EINVAL */
    p = block(size);
    if (!p) return 12;                                                                    /* ENOMEM */
    *out = p;
    return 0;
}

void dcc_ff_free(void *p)
{
    struct dcc_mem_head *h = head_of(p);
    if (!p) return;
    if (!h) { free(p); return; }
    h->mark_a = 0;
    free(h->real);
}

void *dcc_ff_realloc(void *p, size_t size)
{
    struct dcc_mem_head *h = head_of(p);
    void *next;
    if (p && !h) return realloc(p, size);
    next = block(size ? size : 1u);
    if (!next) return NULL;
    if (h) { memcpy(next, p, h->size < size ? h->size : size); dcc_ff_free(p); }
    return next;
}
