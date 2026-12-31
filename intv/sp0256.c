// license:GPL-2.0+
// copyright-holders:Joseph Zbiciak,Tim Lindner
/* The SP0256 speech chip of the Intellivoice, with the SPB640 that feeds it:
 * MAME's src/devices/sound/sp0256.cpp in plain C, outside its framework. */
#include <string.h>
#include "sp0256.h"
#include "../core/gr_port.h"
#define PER_PAUSE 64
#define PER_NOISE 64
#define FIFO_ADDR (0x1800 << 3)
sp0256_t sp; static const uint8_t *s_rom; /* 2 KB at 0x1000 */
static const int16_t qtbl[128] = {
    0, 9, 17, 25, 33, 41, 49, 57, 65, 73, 81, 89, 97, 105, 113, 121,
    129, 137, 145, 153, 161, 169, 177, 185, 193, 201, 209, 217, 225, 233, 241, 249,
    257, 265, 273, 281, 289, 297, 301, 305, 309, 313, 317, 321, 325, 329, 333, 337,
    341, 345, 349, 353, 357, 361, 365, 369, 373, 377, 381, 385, 389, 393, 397, 401,
    405, 409, 413, 417, 421, 425, 427, 429, 431, 433, 435, 437, 439, 441, 443, 445,
    447, 449, 451, 453, 455, 457, 459, 461, 463, 465, 467, 469, 471, 473, 475, 477,
    479, 481, 482, 483, 484, 485, 486, 487, 488, 489, 490, 491, 492, 493, 494, 495,
    496, 497, 498, 499, 500, 501, 502, 503, 504, 505, 506, 507, 508, 509, 510, 511};
#define CR(l, s, p, d, f, c5, ca) ((l) | (s) << 4 | (p) << 8 | (d) << 12 | (f) << 13 | (c5) << 14 | (ca) << 15)
enum { AM = 0, PR, B0, F0, B1, F1, B2, F2, B3, F3, B4, F4, B5, F5, IA, IP };
static const uint16_t datafmt[] = {
    CR(0,0,0,0,0,0,1), CR(8,0,AM,0,0,0,1), CR(8,0,PR,0,0,0,0), CR(8,0,B0,0,0,0,0), CR(8,0,F0,0,0,0,0), CR(8,0,B1,0,0,0,0),
    CR(8,0,F1,0,0,0,0), CR(8,0,B2,0,0,0,0), CR(8,0,F2,0,0,0,0), CR(8,0,B3,0,0,0,0), CR(8,0,F3,0,0,0,0), CR(8,0,B4,0,0,0,0),
    CR(8,0,F4,0,0,0,0), CR(8,0,B5,0,0,0,0), CR(8,0,F5,0,0,0,0), CR(8,0,IA,0,0,0,0), CR(8,0,IP,0,0,0,0), CR(6,2,AM,0,0,0,1),
    CR(8,0,PR,0,0,0,0), CR(4,3,B3,0,0,0,0), CR(6,2,F3,0,0,0,0), CR(7,1,B4,0,0,0,0), CR(6,2,F4,0,0,0,0), CR(8,0,B5,0,0,0,0),
    CR(8,0,F5,0,0,0,0), CR(6,2,AM,0,0,0,1), CR(8,0,PR,0,0,0,0), CR(6,1,B3,0,0,0,0), CR(7,1,F3,0,0,0,0), CR(8,0,B4,0,0,0,0),
    CR(8,0,F4,0,0,0,0), CR(8,0,B5,0,0,0,0), CR(8,0,F5,0,0,0,0), CR(0,0,0,0,0,1,0), CR(6,2,AM,0,0,0,0), CR(6,2,F3,0,1,0,0),
    CR(6,2,F4,0,1,0,0), CR(8,0,F5,0,1,0,0), CR(0,0,0,0,0,1,0), CR(6,2,AM,0,0,0,0), CR(7,1,F3,0,1,0,0), CR(8,0,F4,0,1,0,0),
    CR(8,0,F5,0,1,0,0), 0, 0, CR(4,2,AM,1,0,0,0), CR(5,0,PR,1,0,0,0), CR(3,4,B0,1,0,0,0),
    CR(3,3,F0,1,0,0,0), CR(3,4,B1,1,0,0,0), CR(3,3,F1,1,0,0,0), CR(3,4,B2,1,0,0,0), CR(3,3,F2,1,0,0,0), CR(3,3,B3,1,0,0,0),
    CR(4,2,F3,1,0,0,0), CR(4,1,B4,1,0,0,0), CR(4,2,F4,1,0,0,0), CR(5,0,B5,1,0,0,0), CR(5,0,F5,1,0,0,0), CR(4,2,AM,1,0,0,0),
    CR(5,0,PR,1,0,0,0), CR(4,1,B0,1,0,0,0), CR(4,2,F0,1,0,0,0), CR(4,1,B1,1,0,0,0), CR(4,2,F1,1,0,0,0), CR(4,1,B2,1,0,0,0),
    CR(4,2,F2,1,0,0,0), CR(4,1,B3,1,0,0,0), CR(5,1,F3,1,0,0,0), CR(5,0,B4,1,0,0,0), CR(5,0,F4,1,0,0,0), CR(5,0,B5,1,0,0,0),
    CR(5,0,F5,1,0,0,0), CR(0,0,0,0,0,1,0), CR(6,2,AM,0,0,0,0), CR(5,3,F0,0,1,0,0), CR(5,3,F1,0,1,0,0), CR(5,3,F2,0,1,0,0),
    CR(0,0,0,0,0,1,0), CR(6,2,AM,0,0,0,0), CR(6,2,F0,0,1,0,0), CR(6,2,F1,0,1,0,0), CR(6,2,F2,0,1,0,0), CR(6,2,AM,0,0,0,1),
    CR(8,0,PR,0,0,0,0), CR(3,4,B0,0,0,0,0), CR(5,3,F0,0,0,0,0), CR(3,4,B1,0,0,0,0), CR(5,3,F1,0,0,0,0), CR(3,4,B2,0,0,0,0),
    CR(5,3,F2,0,0,0,0), CR(4,3,B3,0,0,0,0), CR(6,2,F3,0,0,0,0), CR(7,1,B4,0,0,0,0), CR(6,2,F4,0,0,0,0), CR(5,0,IA,0,0,0,0),
    CR(5,0,IP,0,0,0,0), CR(6,2,AM,0,0,0,1), CR(8,0,PR,0,0,0,0), CR(6,1,B0,0,0,0,0), CR(6,2,F0,0,0,0,0), CR(6,1,B1,0,0,0,0),
    CR(6,2,F1,0,0,0,0), CR(6,1,B2,0,0,0,0), CR(6,2,F2,0,0,0,0), CR(6,1,B3,0,0,0,0), CR(7,1,F3,0,0,0,0), CR(8,0,B4,0,0,0,0),
    CR(8,0,F4,0,0,0,0), CR(5,0,IA,0,0,0,0), CR(5,0,IP,0,0,0,0), CR(4,2,AM,1,0,0,0), CR(5,0,PR,1,0,0,0), CR(3,3,B3,1,0,0,0),
    CR(4,2,F3,1,0,0,0), CR(4,1,B4,1,0,0,0), CR(4,2,F4,1,0,0,0), CR(5,0,B5,1,0,0,0), CR(5,0,F5,1,0,0,0), CR(4,2,AM,1,0,0,0),
    CR(5,0,PR,1,0,0,0), CR(4,1,B3,1,0,0,0), CR(5,1,F3,1,0,0,0), CR(5,0,B4,1,0,0,0), CR(5,0,F4,1,0,0,0), CR(5,0,B5,1,0,0,0),
    CR(5,0,F5,1,0,0,0), CR(6,2,AM,0,0,0,0), CR(8,0,PR,0,0,0,0), CR(6,2,AM,0,0,0,1), CR(8,0,PR,0,0,0,0), CR(3,4,B0,0,0,0,0),
    CR(5,3,F0,0,0,0,0), CR(3,4,B1,0,0,0,0), CR(5,3,F1,0,0,0,0), CR(3,4,B2,0,0,0,0), CR(5,3,F2,0,0,0,0), CR(4,3,B3,0,0,0,0),
    CR(6,2,F3,0,0,0,0), CR(7,1,B4,0,0,0,0), CR(6,2,F4,0,0,0,0), CR(8,0,B5,0,0,0,0), CR(8,0,F5,0,0,0,0), CR(5,0,IA,0,0,0,0),
    CR(5,0,IP,0,0,0,0), CR(6,2,AM,0,0,0,1), CR(8,0,PR,0,0,0,0), CR(6,1,B0,0,0,0,0), CR(6,2,F0,0,0,0,0), CR(6,1,B1,0,0,0,0),
    CR(6,2,F1,0,0,0,0), CR(6,1,B2,0,0,0,0), CR(6,2,F2,0,0,0,0), CR(6,1,B3,0,0,0,0), CR(7,1,F3,0,0,0,0), CR(8,0,B4,0,0,0,0),
    CR(8,0,F4,0,0,0,0), CR(8,0,B5,0,0,0,0), CR(8,0,F5,0,0,0,0), CR(5,0,IA,0,0,0,0), CR(5,0,IP,0,0,0,0), CR(0,0,0,0,0,1,0),
    CR(6,2,AM,0,0,0,0), CR(8,0,PR,0,0,0,0), CR(5,3,F0,0,1,0,0), CR(5,3,F1,0,1,0,0), CR(5,3,F2,0,1,0,0), CR(5,0,IA,0,0,0,0),
    CR(5,0,IP,0,0,0,0), CR(0,0,0,0,0,1,0), CR(6,2,AM,0,0,0,0), CR(8,0,PR,0,0,0,0), CR(6,2,F0,0,1,0,0), CR(6,2,F1,0,1,0,0),
    CR(6,2,F2,0,1,0,0), CR(5,0,IA,0,0,0,0), CR(5,0,IP,0,0,0,0)};
static const int16_t df_idx[16 * 8] = {
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    17, 22, 17, 24, 25, 30, 25, 32,
    83, 94, 129, 142, 97, 108, 145, 158,
    83, 96, 129, 144, 97, 110, 145, 160,
    73, 77, 74, 77, 78, 82, 79, 82,
    33, 36, 34, 37, 38, 41, 39, 42,
    127, 128, 127, 128, 127, 128, 127, 128,
    1, 14, 1, 16, 1, 14, 1, 16,
    45, 56, 45, 58, 59, 70, 59, 72,
    161, 166, 162, 166, 169, 174, 170, 174,
    111, 116, 111, 118, 119, 124, 119, 126,
    161, 168, 162, 168, 169, 176, 170, 176,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    0, 0, 0, 0, 0, 0, 0, 0};
static uint32_t rev32(uint32_t v) { uint32_t o = 0; for (int i = 0; i < 32; i++) o |= (v >> i & 1) << (31 - i); return o; }
void sp0256_reset(const uint8_t *rom) { memset(&sp, 0, sizeof sp); s_rom = rom; sp.halted = 1; sp.rpt = -1; sp.rng = 1; sp.lrq = 1; sp.page = 0x1000 << 3; }
static uint32_t getb(int len)
{
    uint32_t d;
    if (sp.fifo_sel) { d = (uint32_t)(sp.fifo[(sp.ftail + 1) & 63] << 10 | sp.fifo[sp.ftail & 63]) >> sp.fbit; sp.fbit += (uint32_t)len; if (sp.fbit >= 10) { sp.ftail++; sp.fbit -= 10; } }
    else { const int a = sp.pc >> 3; const uint8_t x = (a & 0xf800) == 0x1000 ? s_rom[a & 0x7ff] : 0, y = ((a + 1) & 0xf800) == 0x1000 ? s_rom[(a + 1) & 0x7ff] : 0; d = (uint32_t)(y << 8 | x) >> (sp.pc & 7); sp.pc += len; }
    return d & ((1u << len) - 1);
}
static int16_t iq(uint8_t x) { return x & 0x80 ? qtbl[0x7f & -x] : (int16_t)-qtbl[x]; }
static void micro(void)
{
    while (sp.rpt <= 0)
    {
        if (sp.halted && !sp.lrq) { sp.pc = sp.ald | 0x1000 << 3; sp.fifo_sel = 0; sp.halted = 0; sp.lrq = 1; sp.ald = 0; memset(sp.r, 0, 16); }
        if (sp.halted) { sp.rpt = 1; sp.lrq = 1; sp.ald = 0; memset(sp.r, 0, 16); return; }
        const uint32_t im = getb(4), op = getb(4); int rep = 0, xfer = 0;
        switch (op)
        {
        case 0: if (im) sp.page = rev32(im) >> 13; else { const int t = sp.stack; sp.stack = 0; if (!t) { sp.halted = 1; sp.pc = 0; } else sp.pc = t; xfer = 1; } break;
        case 0xe: case 0xd: { const int t = (int)(sp.page | rev32(im) >> 17 | rev32(getb(8)) >> 21); if (op == 0xd) sp.stack = (sp.pc + 7) & ~7; sp.pc = t; xfer = 1; break; }
        case 1: sp.mode = (im & 8) >> 2 | (im & 4) | (im & 3) << 4; break;
        default: rep = (int)(im | (sp.mode & 0x30)); break;
        }
        if (op != 1) sp.mode &= 0xf;
        if (xfer) { sp.fifo_sel = sp.pc == FIFO_ADDR; if (sp.fifo_sel && sp.fbit) { if (sp.ftail < sp.fhead) sp.ftail++; sp.fbit = 0; } continue; }
        if (!rep) continue;
        sp.rpt = rep + 1; const int i = (int)(op << 3 | (sp.mode & 6)), i0 = df_idx[i], i1 = df_idx[i + 1]; if (i0 < 0) continue;
        for (int k = i0; k <= i1; k++)
        {
            const uint16_t cr = datafmt[k]; const int len = cr & 15, shf = cr >> 4 & 15, prm = cr >> 8 & 15;
            if (cr & 0x8000) memset(sp.r, 0, 16); if (cr & 0x4000) sp.r[B5] = sp.r[F5] = 0; if (!len) continue;
            int v = (int)getb(len); if (cr & 0x1000 && v & 1 << (len - 1)) v |= -1 * (1 << len); v *= 1 << shf;
            if (cr & 0x2000) sp.r[prm] = (uint8_t)((sp.r[prm] & ((1 << shf) - 1) << 0) | v); else if (cr & 0x1000) sp.r[prm] = (uint8_t)(sp.r[prm] + v); else sp.r[prm] = (uint8_t)v;
        }
        if (op == 0xf) sp.r[1] = PER_PAUSE;
        sp.amp = (sp.r[0] & 0x1f) << (sp.r[0] >> 5); sp.cnt = 0; sp.per = sp.r[1]; for (int j = 0; j < 6; j++) { sp.b[j] = iq(sp.r[2 + 2 * j]); sp.f[j] = iq(sp.r[3 + 2 * j]); } sp.interp = sp.r[14] || sp.r[15];
        break;
    }
}
int GR_HOT(sp0256_sample)(void) /* 9286 a second */
{
    for (;;)
    {
        if (sp.rpt <= 0) micro();
        int go = 0; int16_t s = 0;
        if (sp.per) { if (sp.cnt <= 0) { sp.cnt += sp.per; s = (int16_t)sp.amp; sp.rpt--; go = sp.interp; memset(sp.z, 0, sizeof sp.z); } else sp.cnt--; }
        else { if (--sp.cnt <= 0) { go = sp.interp; sp.cnt = PER_NOISE; sp.rpt--; memset(sp.z, 0, sizeof sp.z); } const int bit = sp.rng & 1; sp.rng = sp.rng >> 1 ^ (bit ? 0x4001 : 0); s = (int16_t)(bit ? sp.amp : -sp.amp); }
        if (go) { sp.r[0] = (uint8_t)(sp.r[0] + sp.r[14]); sp.r[1] = (uint8_t)(sp.r[1] + sp.r[15]); sp.amp = (sp.r[0] & 0x1f) << (sp.r[0] >> 5); sp.per = sp.r[1]; }
        if (sp.rpt <= 0) continue;
        for (int j = 0; j < 6; j++) { s = (int16_t)(s + (sp.b[j] * sp.z[j][1] >> 9)); s = (int16_t)(s + (sp.f[j] * sp.z[j][0] >> 8)); sp.z[j][1] = sp.z[j][0]; sp.z[j][0] = s; }
        return (s > 8191 ? 8191 : s < -8192 ? -8192 : s) * 4;
    }
}
uint16_t sp0256_read(int o) { return o ? (sp.fhead - sp.ftail >= 64 ? 0x8000 : 0) : (uint16_t)(sp.lrq << 15); }
void sp0256_write(int o, uint16_t d)
{
    if (!o) { if (sp.lrq) { sp.lrq = 0; sp.ald = (d & 0xff) << 4; } }
    else if (d & 0x400) sp0256_reset(s_rom); else if (sp.fhead - sp.ftail < 64) sp.fifo[sp.fhead++ & 63] = d & 0x3ff;
}
