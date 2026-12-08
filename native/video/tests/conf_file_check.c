/* Reads a settings file given on the command line with the C parser of the radio (dcc_tsconf.h) and prints what it makes of it. Used by hand and by
 * the rehearsal to prove that tools/diagnose.cjs writes files the radio accepts: conf_file_check <file> [--tables-required]. */
#include <stdio.h>
#include <string.h>
#include "dcc_tsconf.h"
int main(int argc, char **argv)
{
    static char text[DCC_TSCONF_MAX_BYTES + 8];
    struct dcc_tsf_cfg cfg;
    struct dcc_tsconf_result r;
    FILE *f;
    size_t n;
    if (argc < 2) { fprintf(stderr, "usage: conf_file_check <file> [--tables-required]\n"); return 2; }
    f = fopen(argv[1], "rb");
    if (!f) { perror("open"); return 2; }
    n = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    dcc_tsf_default_cfg(&cfg);
    dcc_tsconf_parse(text, n, &cfg, &r);
    printf("status=%d line=%u keys=%u unknown=%u profile_u=%d pmt=0x%x pcr=0x%x video=0x%x packets=%u ms=%u lead90k=%u tables=%u\n", r.status, r.error_line, r.keys, r.unknown, r.profile_u,
           cfg.pmt_pid, cfg.pcr_pid, cfg.video_pid, cfg.block_packets, cfg.block_ms, (unsigned)cfg.lead_90k, cfg.have_tables);
    if (r.status != DCC_TSCONF_OK) return 1;
    if (argc > 2 && !cfg.have_tables) return 1;
    return 0;
}
