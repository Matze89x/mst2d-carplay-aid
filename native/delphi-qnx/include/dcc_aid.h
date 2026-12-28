#ifndef DCC_AID_H
#define DCC_AID_H

#include "dcc_qnx.h"

/* Which cluster the car has (beta.36): 1 = 12.3" (AID 1, window 800 x 480), 2 = 10.25" (AID 2, window 1010 x 376), 0 = not known yet.
 * The video part recognises it by the size of the factory encoder's input buffer (dcc_feed.h) and writes the digit into two files:
 *   DCC_AID_RAM   for the parts running now (the CarPlay part reads it at every connection, the menu when it writes display numbers)
 *   DCC_AID_KEEP  kept over switch-off, so the next start begins with the right window before the encoder has run
 * The files hold one digit and nothing about the car. */
#define DCC_AID_RAM "/dev/shmem/mst2-eu-aid"
#define DCC_AID_KEEP "/persistence/mst2-eu-aid"

static inline uint32_t dcc_aid_read_file(const char *path)
{
    char c = 0;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0u;
    if (read(fd, &c, 1) != 1) c = 0;
    close(fd);
    return c == '1' ? 1u : c == '2' ? 2u : 0u;
}

/* The kind for now: what was recognised since this start, else what was kept, else 0. */
static inline uint32_t dcc_aid_read(void)
{
    uint32_t kind = dcc_aid_read_file(DCC_AID_RAM);
    return kind ? kind : dcc_aid_read_file(DCC_AID_KEEP);
}

static inline void dcc_aid_write_file(const char *path, uint32_t kind)
{
    char c = (char)('0' + kind);
    int fd;
    if (kind != 1u && kind != 2u) return;
    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return;
    (void)write(fd, &c, 1);
    close(fd);
}

#endif
