/* The CP1610 of the Intellivision. Included by intv.c, which gives
 * RD(address) and WR(address, word). The cycles are those of General
 * Instrument's manual, as in MAME (Frank Palazzolo). */
enum { FS = 0x80, FZ = 0x40, FV = 0x20, FC = 0x10 };
typedef struct { uint16_t r[8]; uint8_t f, ie, pend; int left; } cp1610_t;
static cp1610_t cpu;
static inline void setsz(uint16_t v) { cpu.f = (uint8_t)((cpu.f & ~(FS | FZ)) | (v & 0x8000 ? FS : 0) | (v ? 0 : FZ)); }
static inline void setsz7(uint16_t v) { cpu.f = (uint8_t)((cpu.f & ~(FS | FZ)) | (v & 0x80 ? FS : 0) | (v ? 0 : FZ)); }
static uint16_t alu(int op, uint16_t d, uint16_t s) /* 2 mvi, 3 add, 4 sub, 5 cmp, 6 and, 7 xor: what is kept in the register */
{
    uint32_t t; uint16_t q;
    switch (op)
    {
    case 2: return s;
    case 3: t = (uint32_t)d + s; q = (uint16_t)t; cpu.f = (uint8_t)((cpu.f & ~(FC | FV)) | (t >> 16 ? FC : 0) | (~(d ^ s) & (d ^ q) & 0x8000 ? FV : 0)); setsz(q); return q;
    case 4: case 5: t = (uint32_t)d + (uint16_t)~s + 1; q = (uint16_t)t; cpu.f = (uint8_t)((cpu.f & ~(FC | FV)) | (t >> 16 ? FC : 0) | ((d ^ s) & (d ^ q) & 0x8000 ? FV : 0)); setsz(q); return op == 4 ? q : d;
    case 6: q = d & s; setsz(q); return q;
    default: q = d ^ s; setsz(q); return q;
    }
}
static int cond(int c)
{
    const uint8_t f = cpu.f; int t;
    switch (c & 7)
    {
    case 0: t = 1; break; case 1: t = f & FC; break; case 2: t = f & FV; break; case 3: t = !(f & FS); break; case 4: t = f & FZ; break;
    case 5: t = !(f & FS) != !(f & FV); break; case 6: t = (f & FZ) || !(f & FS) != !(f & FV); break; default: t = !(f & FS) != !(f & FC); break;
    }
    return c & 8 ? !t : t != 0;
}
/* one instruction; whether an interrupt may follow it */
static int GR_HOT(cp_step)(void)
{
    uint16_t *const r = cpu.r; int dbl = 0; uint16_t op = RD(r[7]++) & 0x3ff;
    if (op == 1) { cpu.left -= 4; dbl = 1; op = RD(r[7]++) & 0x3ff; }
    if (op >= 0x280) /* memory to register */
    {
        const int m = op >> 3 & 7, d = op & 7, k = op >> 6 & 7; uint16_t v; int cy = m == 0 ? 10 : m == 6 ? 11 : 8;
        if (m == 0) v = RD(RD(r[7]++));
        else if (m == 6) v = RD(--r[6]);
        else if (dbl) { const uint8_t a = (uint8_t)RD(r[m]); if (m >= 4) r[m]++; const uint8_t b = (uint8_t)RD(r[m]); if (m >= 4) r[m]++; v = (uint16_t)(a | b << 8); cy = 10; }
        else { v = RD(r[m]); if (m >= 4) r[m]++; }
        r[d] = alu(k, r[d], v); cpu.left -= cy; return 1;
    }
    if (op >= 0x240) /* register to memory */
    {
        const int m = op >> 3 & 7, s = op & 7; const uint16_t v = r[s];
        if (m == 0) { const uint16_t a = RD(r[7]++); WR(a, v); cpu.left -= 11; } else { WR(r[m], v); if (m >= 4) r[m]++; cpu.left -= 9; }
        return 0;
    }
    if (op >= 0x200) /* branches */
    {
        const uint16_t o = RD(r[7]++); if (!(op & 16) && cond(op & 15)) { r[7] = (uint16_t)(r[7] + (op & 32 ? ~o : o)); cpu.left -= 9; } else cpu.left -= 7;
        return 1;
    }
    if (op >= 0x80) /* register to register */
    {
        const int s = op >> 3 & 7, d = op & 7, k = op >> 6; const uint16_t v = r[s];
        if (k == 2) { r[d] = v; setsz(v); } else r[d] = alu(k, r[d], v);
        cpu.left -= k == 2 && d > 5 ? 7 : 6; return 1;
    }
    if (op >= 0x40) /* shifts */
    {
        const int d = op & 3, two = op >> 2 & 1; uint16_t v = r[d]; const uint8_t c = cpu.f & FC, o = cpu.f & FV; cpu.left -= 6 + 2 * two;
        switch (op >> 3 & 7)
        {
        case 0: v = two ? (uint16_t)((v & 0xff) * 0x101) : (uint16_t)(v << 8 | v >> 8); setsz7(v); break;
        case 1: v = (uint16_t)(v << (1 + two)); setsz(v); break;
        case 2: case 3:
        {
            const int rot = (op >> 3 & 7) == 2; const uint16_t in = !rot ? 0 : two ? (uint16_t)((c ? 2 : 0) | (o ? 1 : 0)) : (uint16_t)(c ? 1 : 0);
            cpu.f = (uint8_t)((cpu.f & ~(FC | (two ? FV : 0))) | (v & 0x8000 ? FC : 0) | (two && v & 0x4000 ? FV : 0)); v = (uint16_t)(v << (1 + two) | in); setsz(v); break;
        }
        case 4: v = (uint16_t)(v >> (1 + two)); setsz7(v); break;
        case 5: v = (uint16_t)((int16_t)v >> (1 + two)); setsz7(v); break;
        case 6: { const uint16_t in = two ? (uint16_t)((c ? 0x4000 : 0) | (o ? 0x8000 : 0)) : (uint16_t)(c ? 0x8000 : 0); cpu.f = (uint8_t)((cpu.f & ~(FC | (two ? FV : 0))) | (v & 1 ? FC : 0) | (two && v & 2 ? FV : 0)); v = (uint16_t)(v >> (1 + two) | in); setsz7(v); break; }
        default: cpu.f = (uint8_t)((cpu.f & ~(FC | (two ? FV : 0))) | (v & 1 ? FC : 0) | (two && v & 2 ? FV : 0)); v = (uint16_t)((int16_t)v >> (1 + two)); setsz7(v); break;
        }
        r[d] = v; return 0;
    }
    const int d = op & 7;
    switch (op >> 3)
    {
    case 0:
        cpu.left -= 4;
        switch (op)
        {
        case 0: r[7]--; return 0; /* HLT: it stays there */
        case 2: cpu.ie = 1; return 0; case 3: cpu.ie = 0; return 0;
        case 4: { const uint16_t a = RD(r[7]++), b = RD(r[7]++), to = (uint16_t)((a & 0xfc) << 8 | (b & 0x3ff)); const int w = a >> 8 & 3; if (w != 3) r[4 + w] = r[7]; if ((a & 3) == 1) cpu.ie = 1; else if ((a & 3) == 2) cpu.ie = 0; r[7] = to; cpu.left -= 8; return 1; }
        case 6: cpu.f &= ~FC; return 0; case 7: cpu.f |= FC; return 0; default: return 0;
        }
    case 1: setsz(++r[d]); break; case 2: setsz(--r[d]); break; case 3: r[d] = (uint16_t)~r[d]; setsz(r[d]); break;
    case 4: { const uint16_t v = r[d]; r[d] = alu(4, 0, v); break; }
    case 5: r[d] = alu(3, r[d], cpu.f & FC ? 1 : 0); break;
    case 6: if (d < 4) r[d] = (uint16_t)(cpu.f << 8 | cpu.f); break; /* or NOP, SIN */
    default: cpu.f = r[d] & 0xf0; break;
    }
    cpu.left -= 6; return 1;
}
static void GR_HOT(cp_run)(int n)
{
    cpu.left += n;
    while (cpu.left > 0) if (cp_step() && cpu.pend && cpu.ie) { cpu.pend = 0; WR(cpu.r[6]++, cpu.r[7]); cpu.r[7] = 0x1004; cpu.left -= 12; }
}
