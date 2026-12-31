#ifndef SP0256_H
#define SP0256_H
#include <stdint.h>
typedef struct { int rpt, cnt, per, amp, interp, lrq, ald, pc, stack, fifo_sel, halted; uint32_t rng, mode, page, fhead, ftail, fbit; int16_t f[6], b[6], z[6][2]; uint8_t r[16]; uint16_t fifo[64]; } sp0256_t;
extern sp0256_t sp;
void sp0256_reset(const uint8_t *rom);
int sp0256_sample(void);
uint16_t sp0256_read(int o);
void sp0256_write(int o, uint16_t d);
#endif
