/* The Mattel Intellivision: CP1610, STIC, AY-3-8914, and an Intellivoice and
 * an ECS for the cartridges that need them. After MAME's drivers (Frank
 * Palazzolo, Kyle Davis, Joe Zbiciak, stephh, Tim Lindner) and Joe Zbiciak's
 * documents of the machine. The EXEC and the GROM are not here: they are read
 * from /BIOS/exec.bin and /BIOS/grom.bin of the card. */
#include <string.h>
#include "../core/machine.h"
#include "../core/gr_port.h"
#include "../core/ay.h"
#include "sp0256.h"
#include "maps.h"
const char hc_name[] = "pico-Intellivision", hc_extensions[] = ".int .bin .rom .itv .zip";
static const hc_host_t *H; static uint32_t pads[2]; static uint8_t rows_[2];
static uint16_t *cart, *ecs, exec_[4096]; static uint8_t grom[2048], voicerom[2048]; static int has_voice, has_ecs;
static uint8_t have_bios;
static struct
{
    uint16_t ram16[352], stic[64], bt[12][20], cram[2048]; uint8_t ram8[240], gram[512], eram[2048], page[16];
    uint8_t cs, hs, vis, extra, ramat; uint32_t vph; int32_t v0, v1;
} S;
static uint16_t cramat; static ay_t ay, ay2; static const uint16_t *pg[2][16]; /* the words of each 4K, for each page */
static uint16_t pal[16];

/* --- sound ------------------------------------------------------------------------------------------------- */
static int32_t *mix; static int done, target; static uint32_t atcyc; /* samples made and where the CPU is */
static int32_t frame_left; static void sync(void);
static const uint8_t ayr[14] = {0, 2, 4, 11, 1, 3, 5, 12, 7, 6, 13, 8, 9, 10};

/* --- the controllers --------------------------------------------------------------------------------------- */
const hc_key_t hc_keylist[] = {
    {"1", 0, 0, 0x1e}, {"2", 0, 1, 0x1f}, {"3", 0, 2, 0x20}, {"4", 0, 3, 0x21}, {"5", 0, 4, 0x22}, {"6", 0, 5, 0x23}, {"7", 0, 6, 0x24}, {"8", 0, 7, 0x25}, {"9", 1, 0, 0x26},
    {"Clear", 1, 1, 0x2a}, {"0", 1, 2, 0x27}, {"Enter", 1, 3, 0x28}, {"Action top", 1, 4, 0x1a}, {"Action left", 1, 5, 0x04}, {"Action right", 1, 6, 0x07}};
const int hc_nkeys = 15; const uint8_t hc_hid_shift = 0xff, hc_hid_ctrl = 0xff, hc_hid_graph = 0xff;
const uint8_t hc_osk[] = {0, 1, 2, 0xff, 3, 4, 5, 0xff, 6, 7, 8, 0xff, 9, 10, 11, 0xff, 0xfe}; const uint8_t hc_osk_shift = 0xfd;
static const char *const n_side[] = {"Left", "Right", "Both"}, *const n_voice[] = {"Off", "On"};
const hc_option_t hc_options[] = {{"Controller", "Which of the two controllers is pad 1; Both: it moves the two of them", 3, n_side, 0, 0}, {"Intellivoice", "Speech, with your own /BIOS/sp0256-012.bin", 2, n_voice, 1, 1}};
const int hc_noptions = 2; int hc_optval[2] = {0, 1};
static uint8_t hand(int who)
{
    static const uint8_t disc[16] = {0, 0x04, 0x01, 0, 0x08, 0x1c, 0x19, 0x08, 0x02, 0x16, 0x13, 0x02, 0, 0x04, 0x01, 0}; /* by up, down, left, right */
    static const uint8_t key[15] = {0x81, 0x41, 0x21, 0x82, 0x42, 0x22, 0x84, 0x44, 0x24, 0x88, 0x48, 0x28, 0xa0, 0x60, 0xc0};
    const uint32_t p = pads[who]; uint8_t v = disc[p & 15]; if (p & HC_A) v |= 0xa0; if (p & HC_B) v |= 0x60; if (p & HC_X) v |= 0xc0; if (p & HC_Y) v |= 0x28;
    if (!who) for (int i = 0; i < 15; i++) if (rows_[i >> 3] >> (i & 7) & 1) v |= key[i];
    return v;
}
static uint8_t port(int right) { const int o = hc_optval[0]; uint8_t v = o == 2 ? hand(0) | hand(1) : hand(o == 1 ? !right : right); return (uint8_t)~v; }

/* --- memory ------------------------------------------------------------------------------------------------ */
static inline int open_(void) { return S.vis || !S.hs; }
static uint16_t GR_HOT(io_r)(uint16_t a)
{
    if (a < 0x40)
    {
        if (!open_()) return a; const uint16_t v = S.stic[a];
        if (a < 8) return 0x3800 | (v & 0x7ff); if (a < 0x10) return 0x3000 | (v & 0xfff); if (a < 0x18) return v & 0x3fff; if (a < 0x20) return 0x3c00 | (v & 0x3ff);
        if (a == 0x21) { S.cs = 1; return 0x3fff; } if (a >= 0x28 && a < 0x2d) return 0x3ff0 | (v & 15); if (a == 0x30 || a == 0x31) return 0x3ff8 | (v & 7); if (a == 0x32) return 0x3ffc | (v & 3); return 0x3fff;
    }
    if (a < 0x100)
    {
        if ((a & 0xfe) == 0x80 && has_voice) { sync(); return sp0256_read(a & 1); }
        if (a >= 0xf0 && has_ecs) { a &= 15; return a >= 14 ? 0xff : ay2.r[ayr[a]]; }
        return 0xffff;
    }
    if (a < 0x1f0) return S.ram8[a - 0x100];
    if (a < 0x200) { a &= 15; return a >= 14 ? port(a == 14) : ay.r[ayr[a]]; }
    if (a < 0x360) return S.ram16[a - 0x200];
    if (a >= 0x3000 && a < 0x4000) { if (a < 0x3800) return grom[a & 0x7ff]; return open_() ? S.gram[a & 0x1ff] : a & 0x7ff; }
    if (cramat && (a & 0xf800) == cramat) { const uint16_t v = S.cram[a & 0x7ff]; return S.ramat == 1 ? v & 0xff : v; }
    if (has_ecs && (a & 0xf800) == 0x4000) return S.eram[a & 0x7ff];
    return 0xffff;
}
static inline uint16_t RD(uint16_t a)
{
    const uint16_t *p = pg[S.page[a >> 12]][a >> 12];
    if (p) { const uint16_t v = p[a & 0xfff]; if (cramat && (a & 0xf800) == cramat) return io_r(a); return v; }
    if ((uint16_t)(a - 0x200) < 0x160) return S.ram16[a - 0x200];
    return io_r(a);
}
static void GR_HOT(WR)(uint16_t a, uint16_t d)
{
    if ((uint16_t)(a - 0x200) < 0x160) { S.ram16[a - 0x200] = d; return; }
    if (a < 0x40)
    {
        if (!open_()) return; if (a == 0x20) S.hs = 1; else if (a == 0x21) S.cs = 0; else if (a >= 0x18 && a < 0x20) d &= (uint16_t)~(1u << (a & 7));
        S.stic[a] = d; return;
    }
    if (a < 0x100) { if ((a & 0xfe) == 0x80 && has_voice) { sync(); sp0256_write(a & 1, d); } else if (a >= 0xf0 && a < 0xfe && has_ecs) { sync(); ay_write(&ay2, ayr[a & 15], (uint8_t)d); } return; }
    if (a < 0x1f0) { S.ram8[a - 0x100] = (uint8_t)d; return; }
    if (a < 0x200) { if ((a &= 15) < 14) { sync(); ay_write(&ay, ayr[a], (uint8_t)d); } return; }
    if ((a & 0x3800) == 0x3800 && !(a & 0x8000 && cramat == 0xb800)) { if (open_()) S.gram[a & 0x1ff] = (uint8_t)d; if (a < 0x4000) return; }
    if (cramat && (a & 0xf800) == cramat) { S.cram[a & 0x7ff] = d; return; }
    if (has_ecs && (a & 0xf800) == 0x4000) { S.eram[a & 0x7ff] = (uint8_t)d; return; }
    if ((a & 0xfff) == 0xfff && (d & 0xffe) == 0xa50 && d >> 12 == a >> 12) S.page[a >> 12] = d & 1;
}
#include "cp1610.h"
/* the sound up to where the CPU is */
static void sync(void)
{
    int n = target - (int)((int64_t)(frame_left + cpu.left) * target / 14934); if (n > target) n = target; if (n <= done) return;
    ay_render(&ay, mix + done, n - done); if (has_ecs) ay_render(&ay2, mix + done, n - done);
    if (has_voice) for (int i = done; i < n; i++) { S.vph += 13799; if (S.vph >= 65536) { S.vph -= 65536; S.v0 = S.v1; S.v1 = sp0256_sample(); } mix[i] += (S.v0 + ((S.v1 - S.v0) * (int32_t)(S.vph >> 4) >> 12)) * 5 >> 2; }
    done = n;
}
static void run(int n) { frame_left -= n; cp_run(n); }

/* --- the STIC ---------------------------------------------------------------------------------------------- */
enum { FG = 16 };
static void GR_HOT(picture)(int draw)
{
    uint8_t b[176]; const int cd = S.stic[0x30] & 7, rd = S.stic[0x31] & 7, li = S.stic[0x32] & 1, ti = S.stic[0x32] >> 1 & 1; const uint8_t brd = S.stic[0x2c] & 15; uint16_t coll[8] = {0};
    struct { int x, y, h, ps, w, on; uint32_t m; } o[8]; uint8_t csp[20], row_cs = 0; static uint8_t gc[12][20];
    if (S.cs) for (int r = 0, k = 0; r < 12; r++) for (int c = 0; c < 20; c++) { const uint16_t v = S.bt[r][c]; if ((v & 0x1800) != 0x1000 && v & 0x2000) k = (k + 1) & 3; gc[r][c] = S.stic[0x28 + k] & 15; }
    for (int i = 0; i < 8; i++)
    {
        const uint16_t x = S.stic[i], y = S.stic[8 + i]; o[i].on = (x & 0xff) && (x & 0x300); o[i].x = (x & 0xff) - 8 + cd; o[i].y = ((y & 0x7f) - 8 + rd) * 2;
        o[i].ps = (y & 0x200 ? 4 : 1) * (y & 0x100 ? 2 : 1); o[i].h = o[i].ps * (y & 0x80 ? 16 : 8); o[i].w = x & 0x400 ? 16 : 8;
    }
    for (int y = 0; y < 192; y++)
    {
        const int yy = y - 2 * rd, r = yy >> 4; memset(b, 0, sizeof b);
        if (yy >= 0) for (int c = 0; c < 20; c++)
        {
            const uint16_t v = S.bt[r][c]; uint8_t *q = b + cd + c * 8; const int l = yy >> 1 & 7;
            if (S.cs && (v & 0x1800) == 0x1000)
            {
                const uint8_t bg = gc[r][c]; uint8_t c0, c1; if (l < 4) { c0 = v & 7; c1 = v >> 3 & 7; } else { c0 = v >> 6 & 7; c1 = (uint8_t)((v & 0x2000) >> 11 | (v & 0x600) >> 9); }
                memset(q, c0 == 7 ? bg : c0 | FG, 4); memset(q + 4, c1 == 7 ? bg : c1 | FG, 4); continue;
            }
            uint8_t f, bg; if (S.cs) { f = (uint8_t)((v & 0x1000) >> 9 | (v & 7) | FG); bg = gc[r][c]; } else { f = (v & 7) | FG; bg = (uint8_t)((v & 0x2000) >> 11 | (v & 0x1600) >> 9); }
            const uint8_t g = v & 0x800 ? S.gram[(v & 0x1f8) + l] : grom[(S.cs ? v & 0x7f8 : v & 0x1f8) + l];
            for (int k = 0; k < 8; k++) q[k] = g << k & 0x80 ? f : bg;
        }
        /* the eight objects, the first one on top */
        for (int i = 7; i >= 0; i--)
        {
            o[i].m = 0; const int dy = y - o[i].y; if (!o[i].on || dy < 0 || dy >= o[i].h) continue;
            const uint16_t x = S.stic[i], a = S.stic[16 + i], yr = S.stic[8 + i]; const int n = (yr & 0x800 ? o[i].h - 1 - dy : dy) / o[i].ps;
            uint8_t g; if (a & 0x800) { const int k = (a & 0x1f8) + n; g = k < 512 ? S.gram[k] : 0xff; } else g = grom[((a & 0x7f8) + n) & 0x7ff];
            if (!g) continue; if (yr & 0x400) { uint8_t t = 0; for (int k = 0; k < 8; k++) t |= (g >> k & 1) << (7 - k); g = t; }
            uint32_t m = g; if (o[i].w == 16) { m = 0; for (int k = 0; k < 8; k++) if (g >> k & 1) m |= 3u << (2 * k); } o[i].m = o[i].w == 16 ? m : m << 8; /* bit 15 at x */
            const uint8_t col = (uint8_t)((a & 0x1000) >> 9 | (a & 7)); const int back = a & 0x2000, vis = x & 0x200; int hit = 0, edge = 0;
            for (int k = 0, px = o[i].x; k < o[i].w; k++, px++) if (o[i].m << k & 0x8000)
            {
                if (px < (li ? 8 : 0) || px > 158 || (ti && y < 16)) { edge = 1; continue; }
                const uint8_t p = b[px]; if (p & FG) { hit = 1; if (back) continue; } if (vis) b[px] = col | (p & FG);
            }
            if (hit) coll[i] |= 0x100; if (edge) coll[i] |= 0x200;
        }
        for (int i = 0; i < 7; i++) if (o[i].m && S.stic[i] & 0x100) for (int j = i + 1; j < 8; j++) if (o[j].m && S.stic[j] & 0x100 && !(coll[i] >> j & 1))
        { const int d = o[j].x - o[i].x; if (d > -16 && d < 16 && (d >= 0 ? o[i].m << d & 0xffff & o[j].m : o[j].m << -d & 0xffff & o[i].m)) { coll[i] |= (uint16_t)(1 << j); coll[j] |= (uint16_t)(1 << i); } }
        if (!draw) continue;
        const int x0 = li ? 8 : cd; if (x0) memset(b, brd, (size_t)x0); b[159] = brd; if (y < (ti ? 16 : 2 * rd)) memset(b, brd, 160);
        uint32_t *d = (uint32_t *)H->line(24 + y); for (int x = 0; x < 160; x++) { const uint32_t c = pal[b[x] & 15]; d[x] = c << 16 | c; }
    }
    /* objects past the edges: they touch the border too */
    for (int i = 0; i < 8; i++) if (o[i].on) { if (o[i].y < 0 || o[i].y + o[i].h > 192) coll[i] |= 0x200; if (S.stic[i] & 0x100) S.stic[0x18 + i] |= coll[i] & (S.stic[i] & 0x100 ? 0x3ff : 0); }
    (void)csp; (void)row_cs;
}
static void border(int all)
{
    const uint32_t c = pal[S.stic[0x2c] & 15], v = c << 16 | c;
    for (int y = 0; y < 240; y++) if (all || y < 24 || y >= 216) { uint32_t *d = (uint32_t *)H->line(y); for (int x = 0; x < 160; x++) d[x] = v; }
}

/* --- what main.cpp calls ----------------------------------------------------------------------------------- */
void hc_init(const hc_host_t *h)
{
    static const uint8_t c[16][3] = {{0, 0, 0}, {0, 0x2d, 0xff}, {0xff, 0x3d, 0x10}, {0xc9, 0xcf, 0xab}, {0x38, 0x6b, 0x3f}, {0, 0xa7, 0x56}, {0xfa, 0xea, 0x50}, {0xff, 0xfc, 0xff}, {0xbd, 0xac, 0xc8}, {0x24, 0xb8, 0xff}, {0xff, 0xb4, 0x1f}, {0x54, 0x6e, 0}, {0xff, 0x4e, 0x57}, {0xa4, 0x96, 0xff}, {0x75, 0xcc, 0x80}, {0xb5, 0x1a, 0x58}};
    static hc_host_t k; k = *h; H = &k; for (int i = 0; i < 16; i++) pal[i] = h->rgb(c[i][0], c[i][1], c[i][2]);
}
void hc_reset(void)
{
    const uint8_t e = S.extra, r = S.ramat; memset(&S, 0, sizeof S); S.extra = e; S.ramat = r; S.cs = 1; memset(&cpu, 0, sizeof cpu); cpu.r[7] = 0x1000;
    ay_reset(&ay, 1789772, HC_SAMPLERATE); ay_reset(&ay2, 1789772, HC_SAMPLERATE); ay.v14 = ay2.v14 = 1; sp0256_reset(voicerom);
}
static int bios(const char *path, uint8_t *to, uint32_t n) { uint32_t s = 0; uint8_t *b = H->load(path, &s); const int ok = b && s >= n; if (ok) memcpy(to, b, n); if (b) H->free(b); return ok; }
static uint32_t crc32_(const uint8_t *p, uint32_t n) { uint32_t c = ~0u; while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xedb88320u & (0u - (c & 1))); } return ~c; }
static void words(uint16_t *w, const uint8_t *b, uint32_t n) { for (uint32_t i = 0; i < n; i++) w[i] = (uint16_t)(b[2 * i] << 8 | b[2 * i + 1]); }
void hc_stop(void) { if (cart) H->free(cart); if (ecs) H->free(ecs); cart = ecs = NULL; }
/* n words of the cartridge at address a, of page p */
static uint32_t put(uint32_t at, uint32_t total, uint32_t a, uint32_t n, int p)
{
    while (n && at < total && a < 0x10000)
    {
        const uint32_t k = 0x1000 - (a & 0xfff) < n ? 0x1000 - (a & 0xfff) : n; uint16_t *to = cart + 0x10000 * p + a; const uint32_t c = total - at < k ? total - at : k;
        memcpy(to, cart + 0x20000 + at, c * 2); pg[p][a >> 12] = cart + 0x10000 * p + (a & 0xf000); at += c; a += k; n -= k;
    }
    return at;
}
static const char *rom_file(const uint8_t *d, uint32_t size) /* the .rom of the Intellicart, which says where it goes */
{
    const int n = d[1]; uint32_t p = 3; if (n < 1 || n > 32) return "Not an Intellivision cartridge";
    for (int i = 0; i < n; i++)
    {
        if (p + 4 > size) return "The .rom file is cut"; const uint32_t lo = (uint32_t)d[p] << 8, hi = ((uint32_t)d[p + 1] << 8) + 0x100; p += 2;
        if (hi <= lo || p + (hi - lo) * 2 + 2 > size) return "The .rom file is cut"; words(cart + lo, d + p, hi - lo); p += (hi - lo) * 2 + 2; for (uint32_t a = lo >> 12; a <= (hi - 1) >> 12; a++) pg[0][a] = cart + (a << 12);
    }
    return NULL;
}
const char *hc_start(const char *path, uint8_t *data, uint32_t size)
{
    (void)path; hc_stop(); memset(pg, 0, sizeof pg); has_voice = has_ecs = 0; cramat = 0; memset(&S, 0, sizeof S);
    if (size < 512 || size > 0x20000) return "Not an Intellivision cartridge";
    if (!have_bios)
    {
        uint8_t *t = (uint8_t *)H->alloc(8192); if (!t) return "Not enough memory"; const int ok = bios("/BIOS/exec.bin", t, 8192); if (ok) words(exec_, t, 4096); H->free(t);
        if (!ok || !bios("/BIOS/grom.bin", grom, 2048)) return "The console's own ROMs are missing: exec.bin and grom.bin in /BIOS"; have_bios = 1;
    }
    if (!(cart = (uint16_t *)H->alloc(0x30000 * 2))) return "Not enough memory"; memset(cart, 0xff, 0x40000);
    const uint32_t crc = crc32_(data, size); int k = -1; for (int i = 0; i < (int)(sizeof maps / sizeof *maps); i++) if (maps[i].crc == crc) k = i;
    if ((data[0] == 0xa8 || data[0] == 0x41 || data[0] == 0x61) && data[1] < 33 && (data[1] ^ data[2]) == 0xff) { const char *e = rom_file(data, size); if (e) return e; }
    else
    {
        const uint32_t n = size / 2; uint16_t *w = cart + 0x20000; words(w, data, n); uint32_t at = 0;
        if (crc == 0xd7b8208b) for (uint32_t i = 0; i < n; i++) w[i] = (uint16_t)((w[i] & 0xff) | (i + 1 < n ? w[i + 1] & 0xff00 : 0)); /* the common dump of Shark! Shark!: its high bytes are one place late */
        if (k >= 0)
        {
            for (int i = 0; i < 4 && maps[k].at[i]; i++) { const int q = maps[k].at[i]; at = put(at, n, q >> 4 == 4 ? 0x4800 : (uint32_t)(q >> 4) << 12, (uint32_t)(q & 15) << 11, 0); }
            if (maps[k].extra & 4) put(at, n, 0xf000, 0x1000, 1); S.extra = maps[k].extra; const int r = maps[k].ram; if (r) { cramat = r == 0x88 ? 0x8800 : (uint16_t)((r >> 4) << 12); S.ramat = r & 15; }
        }
        else { at = put(0, n, 0x5000, 0x2000, 0); at = put(at, n, 0xd000, 0x1000, 0); at = put(at, n, 0xf000, 0x1000, 0); put(at, n, 0x9000, 0x3000, 0); }
    }
    pg[0][1] = exec_;
    if (S.extra & 1)
    {
        uint8_t *t = (uint8_t *)H->alloc(24576); ecs = (uint16_t *)H->alloc(24576); if (!t || !ecs) return "Not enough memory";
        const int ok = bios("/BIOS/ecs.bin", t, 24576) || (bios("/BIOS/ecs_rom.20", t, 8192) && bios("/BIOS/ecs_rom.70", t + 8192, 8192) && bios("/BIOS/ecs_rom.e0", t + 16384, 8192)); if (ok) words(ecs, t, 12288); H->free(t);
        if (!ok) return "This cartridge is for the ECS computer: its ROM ecs.bin goes in /BIOS";
        pg[1][2] = ecs; pg[0][7] = ecs + 4096; pg[1][14] = ecs + 8192; has_ecs = 1;
    }
    if (hc_optval[1]) has_voice = bios("/BIOS/sp0256-012.bin", voicerom, 2048);
    for (int i = 0; i < 16; i++) if (i != 2 && i != 7 && i != 14 && i != 15) pg[1][i] = pg[0][i];
    hc_reset(); return NULL;
}
int hc_fps(void) { return 60; }
int GR_HOT(hc_frame)(int draw, int16_t *audio)
{
    static int32_t m[HC_MAX_SAMPLES]; mix = m; target = HC_SAMPLERATE / 60; done = 0; memset(m, 0, sizeof(int32_t) * (size_t)target); frame_left = 14934;
    const int on = S.hs, rd = S.stic[0x31] & 7; int at = 3790, t; (void)on;
    if (draw) { if (S.hs) border(0); else border(1); } if (S.hs) picture(draw); S.hs = 0; /* what was fetched in the last picture */
    S.vis = 1; cpu.pend = 1; run(3790); S.vis = 0; cpu.pend = 0; if (S.hs) cpu.left -= 42;
    for (int r = 0; r < 12; r++) { t = 3933 + 114 * rd + 912 * r; run(t - at); at = t; for (int c = 0; c < 20; c++) S.bt[r][c] = S.ram16[r * 20 + c]; if (S.hs) cpu.left -= 110; }
    if (!rd && S.hs) { t = 3933 + 912 * 12; if (t > 14934) t = 14934; run(t - at); at = t; cpu.left -= 110; } run(14934 - at); frame_left = 0; const int l = cpu.left; cpu.left = 0; sync(); cpu.left = l;
    for (int i = 0; i < target; i++) { int32_t s = m[i] * 3 / 4; s = s > 32767 ? 32767 : s < -32768 ? -32768 : s; audio[2 * i] = audio[2 * i + 1] = (int16_t)s; }
    return target;
}
void hc_canvas(int *w, int *h) { *w = 320; *h = 240; }
void hc_keys(const uint8_t r[16]) { rows_[0] = r[0]; rows_[1] = r[1]; }
void hc_pads(uint32_t a, uint32_t b) { pads[0] = a; pads[1] = b; }
int hc_typing(void) { return 0; } int hc_disk_dirty(void) { return 0; } void hc_disk_clean(void) {} const uint8_t *hc_disk(uint32_t *n) { *n = 0; return NULL; }
const char *hc_insert(uint8_t *d, uint32_t n) { (void)d; (void)n; return "No drive"; } int hc_disk_led(void) { return 0; } uint8_t *hc_battery(uint32_t *n) { *n = 0; return NULL; }
int hc_state(hc_state_fn fn, void *ctx, int loading) { (void)loading; return fn(ctx, &S, sizeof S) && fn(ctx, &cpu, sizeof cpu) && fn(ctx, &ay, sizeof ay) && fn(ctx, &ay2, sizeof ay2) && fn(ctx, &sp, sizeof sp); }
