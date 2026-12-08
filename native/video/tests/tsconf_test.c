/* Host test for include/dcc_tsconf.h (the optional stream settings file). */
#include "dcc_tsconf.h"
#include <stdio.h>
#include <string.h>

static int failures;
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) ++failures; }

static struct dcc_tsconf_result run(const char *text, struct dcc_tsf_cfg *cfg)
{
    struct dcc_tsconf_result r;
    dcc_tsconf_parse(text, strlen(text), cfg, &r);
    return r;
}

static void hex188(char *out, unsigned first, unsigned fill)
{
    static const char d[] = "0123456789abcdef";
    unsigned i;
    for (i = 0; i < 188u; ++i) { unsigned b = i == 0 ? 0x47u : (i == 1 ? first : fill); out[2 * i] = d[b >> 4]; out[2 * i + 1] = d[b & 15u]; }
    out[376] = 0;
}

int main(void)
{
    struct dcc_tsf_cfg cfg, before;
    struct dcc_tsconf_result r;
    char text[2200], pat[400], pmt[400];
    puts("stream settings file (dcc_tsconf)");

    dcc_tsf_default_cfg(&cfg);
    r = run("", &cfg);
    check(r.status == DCC_TSCONF_OK && r.keys == 0 && !r.profile_u && cfg.block_packets == 34, "empty file: defaults, no keys");
    r = run("# only a comment\n\n   \n\t# another\n", &cfg);
    check(r.status == DCC_TSCONF_OK && r.keys == 0, "comments and blank lines");

    r = run("profile=u\n", &cfg);
    check(r.status == DCC_TSCONF_OK && r.profile_u == 1 && r.keys == 1, "profile=u");
    r = run("profile = w \r\n", &cfg);
    check(r.status == DCC_TSCONF_OK && r.profile_u == 0, "profile=w with blanks and CRLF");

    dcc_tsf_default_cfg(&cfg);
    r = run("pat_pid=0\npmt_pid=0x0100\npcr_pid = 101\nvideo_pid=0X102\nblock_packets=20\nblock_ms=25\npsi_repeat=40\nlead_ms=200\npes_dts=0\nkey_rai=1\npmt_descriptors=0\n", &cfg);
    check(r.status == DCC_TSCONF_OK && r.keys == 11, "all numeric keys accepted");
    check(cfg.pmt_pid == 0x100 && cfg.pcr_pid == 0x101 && cfg.video_pid == 0x102 && cfg.pat_pid == 0, "PIDs are hexadecimal, with or without 0x");
    check(cfg.block_packets == 20 && cfg.block_ms == 25 && cfg.psi_repeat == 40 && cfg.lead_90k == 18000, "decimal values; lead in ms is stored as 90 kHz ticks");
    check(cfg.pes_dts == 0 && cfg.key_rai == 1 && cfg.pmt_descriptors == 0 && !cfg.have_tables, "flags");

    dcc_tsf_default_cfg(&cfg); before = cfg;
    r = run("future_key=7\nblock_ms=10\nanother = x\n", &cfg);
    check(r.status == DCC_TSCONF_OK && r.unknown == 2 && r.keys == 1 && cfg.block_ms == 10, "unknown keys are counted and ignored");

    /* errors leave the configuration untouched */
    dcc_tsf_default_cfg(&cfg); before = cfg;
    r = run("block_ms=10\nblock_packets=banana\n", &cfg);
    check(r.status == DCC_TSCONF_BAD_VALUE && r.error_line == 2 && memcmp(&cfg, &before, sizeof(cfg)) == 0, "bad value: refused as a whole, line 2 named, nothing applied");
    r = run("pmt_pid=zz\n", &cfg);          check(r.status == DCC_TSCONF_BAD_VALUE && r.error_line == 1, "bad hex PID");
    r = run("pmt_pid=2000\n", &cfg);        check(r.status == DCC_TSCONF_BAD_VALUE, "PID above 0x1fff");
    r = run("block_packets=256\n", &cfg);   check(r.status == DCC_TSCONF_BAD_VALUE, "block_packets above 255");
    r = run("lead_ms=5001\n", &cfg);        check(r.status == DCC_TSCONF_BAD_VALUE, "lead above 5 s");
    r = run("pes_dts=2\n", &cfg);           check(r.status == DCC_TSCONF_BAD_VALUE, "flag 2");
    r = run("profile=x\n", &cfg);           check(r.status == DCC_TSCONF_BAD_VALUE, "profile x");
    r = run("block_ms=\n", &cfg);           check(r.status == DCC_TSCONF_BAD_VALUE, "empty value");
    r = run("block_ms=99999999999\n", &cfg);check(r.status == DCC_TSCONF_BAD_VALUE, "number overflow");
    r = run("just text\n", &cfg);           check(r.status == DCC_TSCONF_BAD_LINE && r.error_line == 1, "line without =");
    r = run("=5\n", &cfg);                  check(r.status == DCC_TSCONF_BAD_LINE, "line without key");
    r = run("pcr_pid=11\nvideo_pid=11\n", &cfg); check(r.status == DCC_TSCONF_BAD_CONFIG, "combination refused by the profile check (PCR PID = video PID)");
    check(memcmp(&cfg, &before, sizeof(cfg)) == 0, "configuration untouched after all the errors");

    /* tables */
    hex188(pat, 0x40, 0xaa); hex188(pmt, 0x50, 0xbb);
    snprintf(text, sizeof(text), "pat_hex=%s\npmt_hex=%s\npmt_pid=50\n", pat, pmt);
    dcc_tsf_default_cfg(&cfg);
    r = run(text, &cfg);
    check(r.status == DCC_TSCONF_OK && cfg.have_tables && cfg.pat[0] == 0x47 && cfg.pat[1] == 0x40 && cfg.pat[2] == 0xaa && cfg.pmt[1] == 0x50 && cfg.pmt[187] == 0xbb,
          "pat_hex and pmt_hex: both taken over byte for byte");
    snprintf(text, sizeof(text), "pat_hex=%s\n", pat);
    dcc_tsf_default_cfg(&cfg);
    r = run(text, &cfg);
    check(r.status == DCC_TSCONF_BAD_TABLE && !cfg.have_tables, "only one table: refused");
    snprintf(text, sizeof(text), "pat_hex=%.374s\npmt_hex=%s\n", pat, pmt);
    r = run(text, &cfg);
    check(r.status == DCC_TSCONF_BAD_TABLE, "table of 187 bytes: refused");
    pat[10] = 'g';
    snprintf(text, sizeof(text), "pat_hex=%s\npmt_hex=%s\n", pat, pmt);
    r = run(text, &cfg);
    check(r.status == DCC_TSCONF_BAD_TABLE && r.error_line == 1, "non-hex character in a table: refused, line named");
    hex188(pat, 0x40, 0xaa); pat[0] = '0'; pat[1] = '0';   /* sync byte 0x00 */
    snprintf(text, sizeof(text), "pat_hex=%s\npmt_hex=%s\n", pat, pmt);
    r = run(text, &cfg);
    check(r.status == DCC_TSCONF_BAD_CONFIG, "table without sync byte: refused by the profile check");

    {   static char big[DCC_TSCONF_MAX_BYTES + 10];
        memset(big, '#', sizeof(big));
        dcc_tsconf_parse(big, sizeof(big), &cfg, &r);
        check(r.status == DCC_TSCONF_TOO_BIG, "file over 3072 bytes: refused");
        dcc_tsconf_parse(big, DCC_TSCONF_MAX_BYTES, &cfg, &r);
        check(r.status == DCC_TSCONF_OK, "file of exactly 3072 bytes (all comment): accepted");
    }
    r = run("block_ms=11", &cfg);
    check(r.status == DCC_TSCONF_OK && cfg.block_ms == 11, "last line without a newline");

    if (failures) { printf("=== FAILED (%d)\n", failures); return 1; }
    puts("=== ALL OK");
    return 0;
}
