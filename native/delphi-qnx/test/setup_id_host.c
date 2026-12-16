/* Host test (hosted libc, no radio): the verdict on the stream ID of SETUP (include/dcc_setup_id.h). */
#include <stddef.h>
#include "../include/dcc_setup_id.h"

extern long write(int, const void *, unsigned long);
extern void _exit(int);
static void out(const char *s) { unsigned long n = 0; while (s[n]) ++n; (void)write(1, s, n); }
static void out_int(unsigned v) { char b[12]; int n = 0, i; if (!v) b[n++] = '0'; while (v) { b[n++] = (char)('0' + v % 10); v /= 10; } for (i = n - 1; i >= 0; --i) (void)write(1, &b[i], 1); }
static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; out("FAIL: "); out(text); out("\n"); } } while (0)

int main(void)
{
    uint64_t id = 12345u;
    CHECK(dcc_setup_id_judge(0, 0, 77, &id) == DCC_SETUP_ID_NO_STREAM && id == 12345u, "no stream 111 in the request: the phone did not ask for it (ID untouched)");
    CHECK(dcc_setup_id_judge(0, 1, 0, &id) == DCC_SETUP_ID_NO_STREAM, "no stream 111, whatever else: still 'did not ask'");
    CHECK(dcc_setup_id_judge(1, 0, 77, &id) == DCC_SETUP_ID_OK && id == 77u, "a plain positive number is usable");
    CHECK(dcc_setup_id_judge(1, 0, 1, &id) == DCC_SETUP_ID_OK && id == 1u, "1 is usable");
    id = 0;
    CHECK(dcc_setup_id_judge(1, 0, -1, &id) == DCC_SETUP_ID_OK && id == 0xffffffffffffffffull, "a negative number (top bit set) is a usable ID, passed on as the same 64 bits");
    CHECK(dcc_setup_id_judge(1, 0, (int64_t)0x8000000000000000ull, &id) == DCC_SETUP_ID_OK && id == 0x8000000000000000ull, "the smallest signed number is usable");
    CHECK(dcc_setup_id_judge(1, 0, (int64_t)0xfedcba9876543210ull, &id) == DCC_SETUP_ID_OK && id == 0xfedcba9876543210ull, "a random 64-bit ID with the top bit set keeps its bits");
    id = 99u;
    CHECK(dcc_setup_id_judge(1, 0, 0, &id) == DCC_SETUP_ID_BAD && id == 99u, "0 is not usable: stream there, ID unusable (ID untouched)");
    CHECK(dcc_setup_id_judge(1, 1, 5, &id) == DCC_SETUP_ID_BAD && id == 99u, "the number could not be read: unusable");
    CHECK(dcc_setup_id_judge(1, -1, -5, &id) == DCC_SETUP_ID_BAD, "a failed read with a stale negative value: unusable");
    CHECK(dcc_setup_id_judge(1, 0, 3, NULL) == DCC_SETUP_ID_OK, "no output pointer: still the verdict");
    out("setup id: "); out_int((unsigned)checks); out(failures ? " checks, FAILED\n" : " checks ok\n");
    if (failures) _exit(1);
    return 0;
}
