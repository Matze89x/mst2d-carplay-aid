#ifndef DCC_VE_LIMIT_H
#define DCC_VE_LIMIT_H
#include <stdint.h>
/* One row: n bytes of luma, n pairs of chroma. `table` serves the bytes left over at the end of a row. Needs NEON. */
void dcc_limit_y(uint8_t *to, const uint8_t *from, uint32_t n, const uint8_t *table);
void dcc_limit_uv(uint8_t *to, const uint8_t *u, const uint8_t *v, uint32_t n, const uint8_t *table);
#endif
