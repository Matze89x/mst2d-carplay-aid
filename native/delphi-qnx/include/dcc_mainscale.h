#ifndef DCC_MAINSCALE_H
#define DCC_MAINSCALE_H
/* 0.5.2.3: display scaling of the MAIN screen (the screen of the radio, not the cluster).
 *
 * The phone is told the size of the radio's screen twice: in pixels and in millimetres. Only the millimetres are made larger here (100, 110, 115,
 * 120 or 125 per cent; any other value counts as 100). The pixels stay, so the video, the touch positions and the load of the radio do not change.
 * iOS 26 and later then draw a larger picture and shrink it to the video, so more fits on the screen; iOS 18 and earlier ignore the millimetres.
 * The phone hears it in the /info answer, so it applies from the next connection on.
 *
 * The idea and the numbers are from xPaiiN/mst2-carplay-vc (MIT), wiki page "Main Display", where it runs in cars on MST2 units: thank you.
 * That project changes the value in a copy of a factory HMI class; this package holds no file of the radio, so the same two numbers are changed
 * where the CarPlay part rewrites the /info answer anyway (airplay_hook.c). No code was taken over.
 *
 * Switch: first characters of DCC_MAINSCALE_FILE, written by the menu (row "Radio screen: scaling (%, iOS 26+)"). No file = 100 = nothing is touched. */
#include <stdint.h>

#define DCC_MAINSCALE_FILE "/dev/shmem/mst2-eu-feat-mainscale"
#define DCC_MAINSCALE_FILE_BYTES 8u
#define DCC_MAINSCALE_MM_MAX 10000

/* The percentage a text names: only 110, 115, 120 and 125 change anything; everything else (also "100", "", "130", "110x") is 100. */
static inline unsigned dcc_mainscale_percent(const char *text, unsigned n)
{
    unsigned i = 0, value = 0;
    if (!text) return 100u;
    while (i < n && text[i] >= '0' && text[i] <= '9' && i < 4u) value = value * 10u + (unsigned)(text[i++] - '0');
    if (i == 0u || i > 3u) return 100u;
    if (i < n && text[i] != '\n' && text[i] != '\r' && text[i] != ' ' && text[i] != '\0') return 100u;
    return value == 110u || value == 115u || value == 120u || value == 125u ? value : 100u;
}

/* Millimetres for a percentage, rounded; a value that is no plausible size (0, negative, above DCC_MAINSCALE_MM_MAX) is left alone. */
static inline int64_t dcc_mainscale_mm(int64_t mm, unsigned percent)
{
    if (percent == 100u || mm <= 0 || mm > DCC_MAINSCALE_MM_MAX) return mm;
    if (percent != 110u && percent != 115u && percent != 120u && percent != 125u) return mm;
    return (mm * (int64_t)percent + 50) / 100;
}

#endif
