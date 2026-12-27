/* The interpreter of trymeaning.py, which explains it. It goes through instructions that Python has taken apart; no byte of
   the program is run by the machine itself. */
#define _GNU_SOURCE
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint32_t u32;
typedef int32_t i32;
typedef uint64_t u64;
typedef int64_t i64;
typedef uint8_t u8;
typedef long double real;

enum { FRAME = 0x0f000000, TOP = 0x0fff0000, ABOVE = 0x0fff1000, FS = 0x0e000000, BACK = 0x0bad0000, HEAP = 0x20000000 };
enum { OK, NEED, LIMIT, WILD, DIVIDE, FULL, ODD };
enum { CELLS = 1 << 21, READS = 1 << 14, ASKS = 1 << 14, EVENTS = 1 << 12, STORES = 1 << 20, CODES = 1 << 20, CALLED = 1 << 16 };
enum { NONE, REG, IMM, MEM, ST };

#define OPS(X) X(MOV) X(MOVZX) X(MOVSX) X(LEA) X(PUSH) X(POP) X(ADD) X(SUB) X(CMP) X(TEST) X(AND) X(OR) X(XOR) X(INC) X(DEC) X(NEG) X(NOT) \
    X(SHL) X(SHR) X(SAR) X(ROL) X(ROR) X(SHLD) X(SHRD) X(IMUL) X(IMUL1) X(MUL) X(DIV) X(IDIV) X(CDQ) X(CWDE) X(SBB) X(ADC) X(XCHG) X(JCC) \
    X(JMP) X(CALL) X(RET) X(LEAVE) X(SET) X(MOVS) X(STOS) X(SCAS) X(CMPS) X(LODS) X(NOP) X(STD) X(CLD) X(SAHF) X(STC) X(CLC) \
    X(FLD) X(FILD) X(FST) X(FIST) X(FADD) X(FSUB) X(FSUBR) X(FMUL) X(FDIV) X(FDIVR) X(FCOM) X(FTST) X(FXCH) X(FCHS) X(FABS) X(FSQRT) X(FSIN) \
    X(FCOS) X(FSINCOS) X(FPTAN) X(FPATAN) X(FLDC) X(FNSTSW) X(FNSTCW) X(FLDCW) X(FRNDINT) X(FYL2X) X(FSCALE) X(F2XM1) X(FPREM) X(FFREE) \
    X(CMC) X(BT) X(BTS) X(PUSHFD) X(POPFD) X(CWD) X(CBW) X(BAD)
#define X(n) O_##n,
enum { OPS(X) O_COUNT };
#undef X
#define X(n) #n " "
const char *op_names(void) { return OPS(X); }

typedef struct { u8 kind, size, reg, high; int8_t base, index; u8 scale, segment; i32 number; } Operand;
typedef struct { u32 at, next; uint16_t op; u8 count, cond, rep, pops, whole, own; i32 args; Operand o[3]; } Code;    /* own: of the function looked at */
typedef struct { u32 key, value, gen; uint16_t epoch; u8 fl, written; u32 segment; } Cell;
typedef struct { u32 key, version, value, asks; u8 fl; } Read;
typedef struct { u32 at; i32 a, b; double x, y; u8 kind, taken; u32 number; } Ask;      /* kind: 0 compare, 1 and, 2 float, 3 table */
enum { INSIDE = 160 };                                                     /* bytes looked at of what a parameter points to in the frame */
typedef struct { u32 target, args[12], self; i32 count, kind; u32 first; i32 size; i32 sizes[4]; u8 there[4], inside[4][INSIDE]; } Event;
typedef struct { u32 key, value; u8 fl; } Store;
typedef struct { u32 low, high; const u8 *data; int kind; } Region;        /* 0 never changes, 1 what is in it may be changed, 2 imports, 3 code */
typedef struct { u32 key, version, value; } Given;
typedef struct { u32 at; i32 how, takes, size[12]; } Known;                          /* how: 0 not entered, 1 entered, 10.. a model */

static Code codes[CODES]; static int ncodes; static i32 code_at[CODES * 2];
static u8 went[CODES];                                                     /* bit 0 not taken, bit 1 taken */
static Cell *cells; static u32 gen = 1; static int used;
static Region regions[64]; static int nregions;
static Given given[4096]; static int ngiven;
static Known known[CALLED];
static u8 *changes; static u32 changes_low, changes_size;                  /* the variables with a value that may have another */

typedef struct {
    Read reads[READS]; int nreads;
    Ask asks[ASKS]; int nasks;
    Event events[EVENTS]; int nevents;
    Store *stores; int nstores;
    u32 eax, edx, need, wild_base, wild_index, wild_at, wild_ea, steps, unset, unset_at, last;
    double result;
    int status, rounded, left;
} Run;
static Run runs[2];
Run *run_of(int k) { return &runs[k]; }
int run_size(void) { return sizeof(Run); }

static u32 r[8]; static real f[8]; static int ftop, fcount;
static int CF, ZF, SF, OF, PF, DF; static u32 fpu_word;
static Run *now; static u32 seed; static int every, epoch; static u32 segment;
static u32 turned[64], questions; static int nturned, loops;                       /* the questions of a run that get the other answer */
static int fa_kind; static i32 fa, fb; static double fx, fy;               /* the last comparison */

/* which ways this run went, and which ways any two runs that were compared to the end */
static struct { u32 at[CODES], back[CODES]; u8 way[CODES]; int n; } gone[2]; static u8 compared[CODES]; static int side_now;
static void note(int i, int way) { if (!gone[side_now].way[i]) gone[side_now].at[gone[side_now].n++] = i; gone[side_now].way[i] |= way; }
static void clear_gone(int k) { while (gone[k].n) { --gone[k].n; gone[k].way[gone[k].at[gone[k].n]] = 0; gone[k].back[gone[k].at[gone[k].n]] = 0; } }

static u32 hash(u32 a, u32 b, u32 c)
{
    u64 h = a * 0x9e3779b97f4a7c15ull ^ b * 0xc2b2ae3d27d4eb4full ^ (u64)(c + 1) * 0x165667b19e3779f9ull;
    h ^= h >> 29; h *= 0xbf58476d1ce4e5b9ull; h ^= h >> 32; h *= 0x94d049bb133111ebull; h ^= h >> 29;
    return (u32)h;
}

/* A made-up value, more often one that a game would have */
static u32 made(u32 key, u32 version)
{
    u32 h = hash(seed, key, version), g = hash(key, seed ^ 0x55aa, version), k = h % 100;
    if (k < 24 || version && seed % 5 == 3 && k > 57) return 0;
    if (k < 42) return 1;
    if (k < 58) return 2 + g % 9;
    if (k < 64) return -1 - g % 4;
    if (k < 76) return HEAP + (g % 0x10000) * 0x1000;
    if (k < 84) return (u32)((i32)(g % 400) - 200) * 65536 + (g >> 12 & 0xffff);
    if (k < 90) return 16 + g % 4000;
    if (k < 94) return 0x61616161 + (g & 0x07070707);
    if (k < 97) { float x = (float)((i32)(g % 20001) - 10000) / 64; u32 v; memcpy(&v, &x, 4); return v; }
    return g;
}

static int changeable(u32 key) { u32 k = (key << 2) - changes_low; return key << 2 >= changes_low && k < changes_size && changes[k]; }

static int region_of(u32 at)
{
    for (int i = 0; i < nregions; i++) if (at >= regions[i].low && at < regions[i].high) return i;
    return -1;
}

static int in_frame(u32 at) { return at >= FRAME && at < ABOVE; }

/* Which call before has changed this variable last: every function that isn't entered changes one in `every` */
static u32 version_of(u32 key, int e)
{
    if (!every || in_frame(key << 2) || key << 2 >= 0xf0000000) return 0;
    if (e > 48) e = 48;
    for (; e > 0; e--) if (hash(seed ^ 0x1234567, key, e) % every == 0) return e;
    return 0;
}

static u32 first_value(u32 key, u32 version, u8 fl, int log)
{
    u32 at = key << 2, v; int q = region_of(at), may = 1;
    if (at >= FS && at < FS + 0x10000) return 0;
    if (at >= FRAME && at < TOP) { if (log && !now->unset++) now->unset_at = now->last; return 0; }
    if (q >= 0) {
        if (regions[q].kind == 2) return at;
        may = regions[q].kind == 1 && changeable(key);
        if (!may) version = 0;
        v = 0;
        for (int i = 0; i < 4 && at + i < regions[q].high; i++) v |= (u32)regions[q].data[at + i - regions[q].low] << 8 * i;
    }
    if (may) {
        if (q < 0 || version || hash(seed, key, 77) & 1) v = made(key, version);
        for (int i = 0; i < ngiven; i++) if (given[i].key == key && given[i].version == version) v = given[i].value;
        if (log && now->nreads < READS) { Read *z = &now->reads[now->nreads++]; z->key = key; z->version = version; z->value = v; z->asks = now->nasks; z->fl = fl; }
    }
    return v;
}

static Cell *cell(u32 key, u8 fl)
{
    u32 h = key * 2654435761u >> 11;
    while (cells[h].gen == gen && cells[h].key != key) h = h + 1 & CELLS - 1;
    Cell *c = &cells[h];
    if (c->gen != gen) {
        used++; c->gen = gen; c->key = key; c->epoch = epoch; c->fl = c->written = 0; c->segment = ~0u;
        c->value = first_value(key, version_of(key, epoch), fl, 1);
    } else if (c->epoch < epoch) {
        u32 v = version_of(key, epoch); int q;
        if (v > c->epoch && ((q = region_of(key << 2)) < 0 || regions[q].kind == 1 && changeable(key))) { c->value = first_value(key, v, fl, 1); c->fl = 0; }
        c->epoch = epoch;
    }
    return c;
}

static u32 rd(u32 at, int size, u8 fl)
{
    Cell *c = cell(at >> 2, fl); int k = at & 3;
    if (k + size <= 4) return size == 4 ? c->value : c->value >> 8 * k & (1u << 8 * size) - 1;
    u64 v = c->value | (u64)cell((at >> 2) + 1, fl)->value << 32;
    return (u32)(v >> 8 * k) & (size == 4 ? ~0u : (1u << 8 * size) - 1);
}

static void put(u32 key, u32 value, u32 mask, u8 fl)
{
    Cell *c = cell(key, 0);
    c->value = c->value & ~mask | value & mask; c->fl = fl; c->written = 1;
    if (c->segment != segment && !in_frame(key << 2) && !(key << 2 >= FS && key << 2 < FS + 0x10000)) {
        c->segment = segment;
        if (now->nstores < STORES) now->stores[now->nstores++].key = key; else now->left = 1;
    }
}

static void wr(u32 at, int size, u32 v, u8 fl)
{
    int k = 8 * (at & 3); u64 mask = (size == 4 ? 0xffffffffull : (1ull << 8 * size) - 1) << k, w = (u64)v << k;
    put(at >> 2, (u32)w, (u32)mask, k ? 0 : fl);
    if (mask >> 32) put((at >> 2) + 1, (u32)(w >> 32), (u32)(mask >> 32), 0);
}

static int bad;
static u32 where(const Operand *o)
{
    return (o->segment ? FS : 0) + (o->base >= 0 ? r[o->base] : 0) + (o->index >= 0 ? r[o->index] * o->scale : 0) + o->number;
}
/* with questions turned round a pointer may be 0 where no game would use it: it gets a place of its own then, the same in both codes */
static u32 tame(u32 at)
{
    if (nturned || loops) { if (at < 0x10000) return 0x6f000000 + at; if (at >= 0xf0000000) return 0x6f100000 + (at & 0xffffff); }
    return at;
}
static u32 place(const Operand *o, int writes)
{
    u32 at = o->segment ? where(o) : tame(where(o)); int q;
    if (at < 0x10000 || at >= 0xf0000000 || writes && (q = region_of(at)) >= 0 && regions[q].kind != 1) {
        bad = 1; now->wild_base = o->base >= 0 ? r[o->base] : 0; now->wild_index = o->index >= 0 ? r[o->index] : 0; now->wild_ea = at;
        return HEAP;
    }
    return at;
}
static u32 get(const Operand *o)
{
    if (o->kind == REG) return o->size == 4 ? r[o->reg] : o->size == 2 ? r[o->reg] & 0xffff : r[o->reg] >> 8 * o->high & 0xff;
    if (o->kind == IMM) return o->size == 4 ? (u32)o->number : (u32)o->number & (1u << 8 * o->size) - 1;
    return rd(place(o, 0), o->size, 0);
}
static void set(const Operand *o, u32 v)
{
    if (o->kind == REG) {
        if (o->size == 4) r[o->reg] = v;
        else if (o->size == 2) r[o->reg] = r[o->reg] & 0xffff0000 | v & 0xffff;
        else r[o->reg] = r[o->reg] & ~(0xffu << 8 * o->high) | (v & 0xff) << 8 * o->high;
    } else wr(place(o, 1), o->size, v, 0);
}
static i32 sx(u32 v, int size) { return size == 4 ? (i32)v : size == 2 ? (int16_t)v : (int8_t)v; }
static u32 zx(u32 v, int size) { return size == 4 ? v : v & (1u << 8 * size) - 1; }
static void szp(u32 v, int size) { v = zx(v, size); ZF = !v; SF = v >> 8 * size - 1 & 1; PF = !__builtin_parity(v & 255); }
static void push(u32 v) { r[4] -= 4; wr(r[4], 4, v, 0); }
static u32 pop(void) { u32 v = rd(r[4], 4, 0); r[4] += 4; return v; }
static void asked(int kind, i32 a, i32 b) { fa_kind = kind; fa = a; fb = b; }
static real st(int k) { return f[ftop + k & 7]; }
static void fpush(real v) { ftop = ftop - 1 & 7; f[ftop] = v; if (fcount < 8) fcount++; }
static real fpop(void) { real v = f[ftop]; ftop = ftop + 1 & 7; if (fcount) fcount--; return v; }
static real rounded(real v) { return (double)v; }                          /* the C library sets the unit to 53 bits */

static real fget(const Operand *o, int whole)
{
    if (o->kind == ST) return st(o->reg);
    u32 at = place(o, 0);
    if (whole) {
        if (o->size == 8) return (real)(i64)(rd(at, 4, 0) | (u64)rd(at + 4, 4, 0) << 32);
        return (real)sx(rd(at, o->size, 0), o->size);
    }
    if (o->size == 4) { u32 v = rd(at, 4, 1); float x; memcpy(&x, &v, 4); return x; }
    if (o->size == 8) { u64 v = rd(at, 4, 2) | (u64)rd(at + 4, 4, 3) << 32; double x; memcpy(&x, &v, 8); return x; }
    real x = 0; u32 w[3] = { rd(at, 4, 0), rd(at + 4, 4, 0), rd(at + 8, 2, 0) }; memcpy(&x, w, 10); return x;
}
static void fput(const Operand *o, real v)
{
    if (o->kind == ST) { f[ftop + o->reg & 7] = v; return; }
    u32 at = place(o, 1);
    if (o->size == 4) { float x = (float)v; u32 w; memcpy(&w, &x, 4); wr(at, 4, w, 1); }
    else if (o->size == 8) { double x = (double)v; u32 w[2]; memcpy(w, &x, 8); wr(at, 4, w[0], 2); wr(at + 4, 4, w[1], 3); }
    else { u32 w[3] = { 0 }; memcpy(w, &v, 10); wr(at, 4, w[0], 0); wr(at + 4, 4, w[1], 0); wr(at + 8, 2, w[2], 0); }
}
static i64 toward(real v, int cut)
{
    if (isnan(v) || fabsl(v) >= 9.2e18L) return INT64_MIN;
    return cut ? (i64)v : (i64)nearbyintl(v);
}

static int holds(int c)
{
    int v;
    switch (c >> 1) {
    case 0: v = OF; break; case 1: v = CF; break; case 2: v = ZF; break; case 3: v = CF | ZF; break;
    case 4: v = SF; break; case 5: v = PF; break; case 6: v = SF != OF; break; default: v = ZF || SF != OF;
    }
    return v ^ c & 1;
}

static Known *known_of(u32 at)
{
    u32 h = at * 2654435761u >> 16;
    while (known[h].at && known[h].at != at) h = h + 1 & CALLED - 1;
    return &known[h];
}
void know(u32 at, i32 how, i32 takes) { Known *k = known_of(at); k->at = at; k->how = how; k->takes = takes; }
void know_size(u32 at, int which, int size) { Known *k = known_of(at); k->size[which] = size > INSIDE ? INSIDE : size; }

static int code_index(u32 at)
{
    u32 h = (at * 2654435761u) >> 11;
    while (code_at[h] && codes[code_at[h] - 1].at != at) h = h + 1 & CODES * 2 - 1;
    return code_at[h] - 1;
}
int add_code(const Code *c)
{
    if (code_index(c->at) >= 0) return 0;
    if (ncodes == CODES) return -1;
    codes[ncodes] = *c;
    u32 h = (c->at * 2654435761u) >> 11;
    while (code_at[h]) h = h + 1 & CODES * 2 - 1;
    code_at[h] = ++ncodes;
    return 1;
}
/* the question before a table of jumps, whether the number is in it: that one can't get another answer */
static int before_table(int i)
{
    for (int n = 0; n < 5 && i >= 0; n++, i = code_index(codes[i].next))
        if (codes[i].op == O_JMP) return codes[i].o[0].kind == MEM && codes[i].o[0].index >= 0;
        else if (n && codes[i].op == O_JCC) return 0;
    return 0;
}
int before_table_at(u32 at) { return before_table(code_index(at)); }
int compared_at(u32 at) { int i = code_index(at); return i < 0 ? 0 : compared[i]; }
int went_at(u32 at) { int i = code_index(at); return i < 0 ? -1 : went[i]; }
void forget(void) { ncodes = 0; memset(code_at, 0, sizeof code_at); memset(went, 0, sizeof went); memset(compared, 0, sizeof compared); clear_gone(0); clear_gone(1); memset(known, 0, sizeof known); nregions = 0; }
void add_region(u32 low, u32 high, const u8 *data, int kind) { regions[nregions++] = (Region){ low, high, data, kind }; }
void set_changes(u8 *p, u32 low, u32 n) { changes = p; changes_low = low; changes_size = n; }
void give(const u32 *p, int n) { ngiven = n > 4096 ? 4096 : n; memcpy(given, p, ngiven * sizeof(Given)); }

static void close_segment(void)
{
    u32 k = now->nevents ? now->events[now->nevents - 1].first : 0;
    for (; k < (u32)now->nstores; k++) {
        Store *s = &now->stores[k]; Cell *c = cell(s->key, 0);
        s->value = c->value; s->fl = c->fl;
    }
    segment++;
}

/* What a C library function would read from a file or a text: made up, but the same for both sides */
static u32 source(u32 n) { u32 key = 0x3e000000 + now->nevents * 256 + (n & 255); return first_value(key, 0, 0, 1); }

static char words[256][64], marks[256][64]; static int nwords, nmarks, mark; static u32 stops_at;                              /* the texts in the function: what a line of a file may be */
void set_words(const char *w, int n) { nwords = n > 256 ? 256 : n; memcpy(words, w, nwords * 64); nmarks = 0;
    for (int i = 0; i < nwords; i++) if (strlen(words[i]) > 1 && !strpbrk(words[i], "% \n\\")) strcpy(marks[nmarks++], words[i]); }
static u32 own_low, own_high; void set_own(u32 low, u32 high) { own_low = low; own_high = high; }
void set_stops(u32 at) { stops_at = at; }

static int text_into(u32 to, const char *s) { int n = 0; do wr(to + n, 1, (u8)s[n], 0); while (s[n++]); return n - 1; }

static void model(int how, u32 sp)
{
    u32 a[8], n = 0; char out[2048], fmt[512];
    for (int i = 0; i < 8; i++) a[i] = 0;
    switch (how) {
    case 17: { u32 x = rd(sp, 4, 0); r[0] = x - 'a' < 26 ? x - 32 : x; return; }                        /* toupper, tolower */
    case 18: { u32 x = rd(sp, 4, 0); r[0] = x - 'A' < 26 ? x + 32 : x; return; }
    case 10: { real v = fpop(); i64 k = toward(v, 1); r[0] = (u32)k; r[2] = (u32)(k >> 32); if (fabsl(v - nearbyintl(v)) < 1e-6L) now->rounded = 1; return; }  /* __ftol */
    case 11: { real v = fpop(); fpush(asinl(v)); return; }
    case 12: { real v = fpop(); fpush(acosl(v)); return; }
    case 13: { real v = fpop(); fpush(atanl(v)); return; }
    case 14: { real y = fpop(), x = fpop(); fpush(atan2l(x, y)); return; }
    case 15: { real y = fpop(), x = fpop(); fpush(powl(x, y)); return; }
    case 16: { real y = fpop(), x = fpop(); fpush(fmodl(x, y)); return; }
    case 25: { u32 x = source(0); r[0] = x > 255 ? hash(seed, 19, 0) & 1 ? x % 3 : x % 5 ? x % 9 : x >> 8 & 255 : x; break; }                 /* getc */
    case 20: case 21: {                                                   /* fscanf, sscanf: file or text, format, places */
        int k = 0; u32 q = rd(sp + 4, 4, 0), p = sp + 8; char c;
        while (k < 511 && (fmt[k] = rd(q + k, 1, 0))) k++;
        fmt[k] = 0;
        u32 stops = source(99) % 23 == 5 ? source(98) % 8 : 99;
        for (k = 0; (c = fmt[k]); k++) if (c == '%') {
            int size = 4, skip = 0;
            for (k++; fmt[k] && strchr("0123456789lh*", fmt[k]); k++) { if (fmt[k] == 'h') size = 2; if (fmt[k] == 'l') size = 8; if (fmt[k] == '*') skip = 1; }
            if (!fmt[k]) break;
            if (fmt[k] == '%' || skip) continue;
            if (n >= stops) break;
            u32 to = rd(p, 4, 0), v = source(n);
            to = tame(to);
            if (to < 0x10000 || to >= 0xf0000000) { bad = 1; now->wild_base = to; now->wild_index = 0; now->wild_ea = to; return; }
            p += 4;
            if (strchr("dixu", fmt[k])) wr(to, size == 2 ? 2 : 4, v, 0);
            else if (strchr("fge", fmt[k])) {
                float x = (float)((i32)(hash(v, 3, 3) % 20001) - 10000) / 64;
                if (size == 8) { double y = x; u32 w[2]; memcpy(w, &y, 8); wr(to, 4, w[0], 2); wr(to + 4, 4, w[1], 3); }
                else { u32 w; memcpy(&w, &x, 4); wr(to, 4, w, 1); }
            } else if (fmt[k] == 'c') wr(to, 1, v, 0);
            else {                                                        /* %s: mostly the words that the function looks for, one after the other */
                if (nmarks && v % 4 && seed % 3) {
                    const char *w = marks[mark % nmarks]; int j; mark += v % 8 != 1;
                    for (j = 0; w[j]; j++) wr(to + j, 1, (u8)w[j], 0);
                    if (v % 64 > 47) j += text_into(to + j, (sprintf(out, "%d", (int)(hash(v, 9, 6) % 9)), out));
                    wr(to + j, 1, 0, 0); n++; continue; }
                if (nwords && v % 5 > 1) { const char *w = words[hash(v, 5, 5) % nwords]; int j; for (j = 0; w[j] && w[j] != ' '; j++) wr(to + j, 1, (u8)w[j], 0); wr(to + j, 1, 0, 0); n++; continue; }
                int len = v % 9; for (int j = 0; j < len; j++) wr(to + j, 1, j == 3 && v & 64 ? '.' : 'a' + hash(v, j, 1) % 4, 0);
                wr(to + len, 1, 0, 0);
            }
            n++;
        }
        r[0] = stops == 0 ? ~0u : n; break; }
    case 22: {                                                            /* sprintf */
        u32 to = rd(sp, 4, 0), q = rd(sp + 4, 4, 0), p = sp + 8; char c;
        while ((c = rd(q++, 1, 0)) && n < 1500) {
            if (c != '%') { out[n++] = c; continue; }
            char one[40] = "%"; int k = 1;
            while ((c = rd(q++, 1, 0)) && strchr("0123456789.-+ lh#*", c) && k < 30) { if (c == '*') { k += sprintf(one + k, "%d", (int)rd(p, 4, 0) % 50); p += 4; } else if (c != 'l') one[k++] = c; }
            one[k++] = c; one[k] = 0;
            if (!c) break;
            if (c == '%') out[n++] = c;
            else if (c == 's') {
                char s[300]; int j = 0; u32 t = rd(p, 4, 0); p += 4;
                t = tame(t);
                if (t < 0x10000 || t >= 0xf0000000) { bad = 1; now->wild_base = t; now->wild_index = 0; now->wild_ea = t; return; }
                while (j < 299 && (s[j] = rd(t + j, 1, 0))) j++;
                s[j] = 0; n += snprintf(out + n, 400, one, s);
            } else if (strchr("fgeE", c)) { u32 w[2] = { rd(p, 4, 2), rd(p + 4, 4, 3) }; double x; memcpy(&x, w, 8); p += 8; if (fabs(x) > 1e15 || isnan(x)) x = 0; n += snprintf(out + n, 300, one, x); }
            else { u32 v = rd(p, 4, 0); p += 4; n += snprintf(out + n, 300, one, v); }
            if (n > 1500) n = 1500;
        }
        out[n] = 0; r[0] = text_into(to, out); break; }
    case 23: {                                                            /* fread */
        u32 to = rd(sp, 4, 0), size = rd(sp + 4, 4, 0) * rd(sp + 8, 4, 0);
        if (size > 4096) size = 4096;
        if (size == 4 && nwords && source(0) % 4) {                       /* a mark, as at the beginning of a file */
            const char *w = words[hash(source(0), 5, 5) % nwords];
            if (strlen(w) == 4) { for (u32 k = 0; k < 4; k++) wr(to + k, 1, (u8)w[k], 0); r[0] = rd(sp + 8, 4, 0); break; }
        }
        for (u32 k = 0; k < size; k++) wr(to + k, 1, (k < 64 ? source(k >> 2) : hash(seed, k >> 2, now->nevents) % 3 ? hash(seed, k >> 2, now->nevents + 7) % 64 * 0x01010101 : 0) >> 8 * (k & 3), 0);
        r[0] = source(200) % 7 ? rd(sp + 8, 4, 0) : 0; break; }
    case 24: {                                                            /* fgets */
        u32 to = rd(sp, 4, 0), v = source(0); int len = v % 12, j;
        if (v % 11 == 4) { r[0] = 0; break; }
        if (nwords && v % 5 > 1) {                                        /* one of its texts, numbers for what follows a % */
            const char *w = words[hash(v, 5, 5) % nwords]; int k = 0;
            for (j = 0; w[j] && k < 200; j++) {
                if (w[j] != '%') { wr(to + k++, 1, (u8)w[j], 0); continue; }
                while (w[j + 1] && strchr("0123456789.lh", w[j + 1])) j++;
                char c = w[++j]; if (!c) break;
                if (c == 's') wr(to + k++, 1, 'a' + v / 7 % 3, 0); else { k += text_into(to + k, (sprintf(out, c == 'f' ? "%d.5" : "%d", (int)(hash(v, j, 6) % 12) - (int)(v & 1)), out)); }
            }
            if (v % 3 == 0 && k < 200) k += text_into(to + k, (sprintf(out, " %d", (int)(hash(v, 99, 6) % 9)), out));
            wr(to + k, 1, '\n', 0); wr(to + k + 1, 1, 0, 0); r[0] = to; break;
        }
        for (j = 0; j < len; j++) { u32 h = hash(v, j, 2); wr(to + j, 1, h % 4 == 0 ? '0' + h / 7 % 10 : h % 4 == 1 ? ',' : h % 4 == 2 ? '*' : 'A' + h / 9 % 26, 0); }
        wr(to + len, 1, '\n', 0); wr(to + len + 1, 1, 0, 0); r[0] = to; break; }
    default: {                                                            /* fills in a record: how = 1000 + 100 * which parameter + its numbers */
        u32 to = rd(sp + 4 * ((how - 1000) / 100), 4, 0);
        if (to) for (n = 0; n < (u32)(how % 100); n++) wr(to + 4 * n, 4, source(n), 0);
        r[0] = source(60); break; }
    }
    r[1] = hash(seed, 11, now->nevents); r[2] = hash(seed, 12, now->nevents);
}

/* how the texts at two places compare, for texts that lie in our file and in the program's */
static int same_text(u32 a, u32 b)
{
    int p = region_of(a), q = region_of(b);
    if (p < 0 || q < 0 || p == q || regions[p].kind == 2 || regions[q].kind == 2) return 0;
    const char *s = (const char *)regions[p].data + (a - regions[p].low), *t = (const char *)regions[q].data + (b - regions[q].low);
    return strncmp(s, t, 400) == 0;
}

/* Goes through a function. fast: a value that it returns is a float */
int run(int side, u32 entry, u32 seed_, int every_, u32 limit, u32 ecx, const u32 *floats, int nfloats)
{
    now = &runs[side]; seed = seed_; every = every_; mark = 0;
    if (!cells) cells = calloc(CELLS, sizeof(Cell));
    if (!now->stores) now->stores = malloc(STORES * sizeof(Store));
    if (++gen == 0) { memset(cells, 0, CELLS * sizeof(Cell)); gen = 1; }
    side_now = side; clear_gone(side); questions = 0; used = 0; epoch = 0; segment = 0; bad = 0; ftop = fcount = 0; CF = ZF = SF = OF = PF = DF = 0; fpu_word = 0x27f;
    now->nreads = now->nasks = now->nevents = now->nstores = now->rounded = now->left = 0; now->unset = 0; now->steps = 0; now->need = 0;
    for (int i = 0; i < 8; i++) r[i] = 0, f[i] = 0;
    r[1] = ecx; r[4] = TOP; r[3] = 0xb0b0b0b0; r[5] = 0xb5b5b5b5; r[6] = 0xb6b6b6b6; r[7] = 0xb7b7b7b7;
    push(BACK);
    u32 pc = entry, a, b, v; int i, k, size; u64 w;
#define STOP(s) do { now->status = s; goto done; } while (0)
    for (;;) {
        if ((i = code_index(pc)) < 0) { now->need = pc; STOP(NEED); }
        Code *c = &codes[i]; const Operand *o = c->o;
        if (!in_frame(r[4])) STOP(ODD);                                   /* the stack has gone astray */
        if (++now->steps > limit) STOP(LIMIT);
        if (used > CELLS / 2) STOP(FULL);
        now->last = pc; pc = c->next; size = o[0].size;
        switch (c->op) {
        case O_MOV: set(&o[0], get(&o[1])); break;
        case O_MOVZX: set(&o[0], get(&o[1])); break;
        case O_MOVSX: set(&o[0], sx(get(&o[1]), o[1].size)); break;
        case O_LEA: set(&o[0], where(&o[1])); break;
        case O_PUSH: v = get(&o[0]); if (o[0].kind == IMM) v = o[0].number; push(v); break;
        case O_POP: v = pop(); set(&o[0], v); break;
        case O_ADD: case O_ADC: a = get(&o[0]); b = zx(get(&o[1]), size); k = c->op == O_ADC ? CF : 0; w = (u64)a + b + k; v = zx((u32)w, size);
            CF = w >> 8 * size & 1; OF = ((a ^ v) & (b ^ v)) >> 8 * size - 1 & 1; szp(v, size); set(&o[0], v); asked(0, sx(v, size), 0); break;
        case O_SUB: case O_CMP: case O_SBB: a = get(&o[0]); b = zx(get(&o[1]), size); k = c->op == O_SBB ? CF : 0; v = zx(a - b - k, size);
            CF = (u64)a < (u64)b + k; OF = ((a ^ b) & (a ^ v)) >> 8 * size - 1 & 1; szp(v, size);
            if (c->op != O_CMP) set(&o[0], v);
            asked(0, sx(a, size), sx(b, size)); break;
        case O_TEST: case O_AND: a = get(&o[0]); b = zx(get(&o[1]), size); v = a & b; CF = OF = 0; szp(v, size); if (c->op == O_AND) set(&o[0], v);
            if (size == 1 && o[0].kind == REG && o[0].high && fa_kind == 2) break;     /* ah after fnstsw: still the comparison of floats */
            if (a == b) asked(0, sx(a, size), 0); else asked(1, a, b); break;
        case O_OR: a = get(&o[0]) | get(&o[1]); CF = OF = 0; szp(a, size); set(&o[0], a); asked(0, sx(a, size), 0); break;
        case O_XOR: a = get(&o[0]) ^ get(&o[1]); CF = OF = 0; szp(a, size); set(&o[0], a); asked(0, sx(a, size), 0); break;
        case O_INC: a = get(&o[0]); v = zx(a + 1, size); OF = v == 1u << 8 * size - 1; szp(v, size); set(&o[0], v); asked(0, sx(v, size), 0); break;
        case O_DEC: a = get(&o[0]); v = zx(a - 1, size); OF = a == 1u << 8 * size - 1; szp(v, size); set(&o[0], v); asked(0, sx(v, size), 0); break;
        case O_NEG: a = get(&o[0]); v = zx(-a, size); CF = a != 0; OF = a && a == v; szp(v, size); set(&o[0], v); asked(0, sx(a, size), 0); break;
        case O_NOT: set(&o[0], ~get(&o[0])); break;
        case O_SHL: case O_SHR: case O_SAR: case O_ROL: case O_ROR:
            a = get(&o[0]); k = c->count > 1 ? get(&o[1]) & 31 : 1; if (!k) break;
            if (c->op == O_SHL) { v = zx(k < 32 ? a << k : 0, size); CF = k <= 8 * size ? a >> 8 * size - k & 1 : 0; OF = CF ^ v >> 8 * size - 1; }
            else if (c->op == O_SHR) { v = a >> k; CF = a >> k - 1 & 1; OF = a >> 8 * size - 1 & 1; }
            else if (c->op == O_SAR) { v = zx(sx(a, size) >> k, size); CF = sx(a, size) >> k - 1 & 1; OF = 0; }
            else { int q = 8 * size, n = c->op == O_ROL ? k % q : (q - k % q) % q; v = n ? zx(a << n | a >> q - n, size) : a; set(&o[0], v); CF = v & 1; break; }
            szp(v, size); set(&o[0], v); asked(0, sx(v, size), 0); break;
        case O_SHLD: case O_SHRD: a = get(&o[0]); b = get(&o[1]); k = get(&o[2]) & 31; if (!k) break;
            v = c->op == O_SHRD ? a >> k | b << 32 - k : a << k | b >> 32 - k; CF = c->op == O_SHRD ? a >> k - 1 & 1 : a >> 32 - k & 1;
            szp(v, 4); set(&o[0], v); asked(0, v, 0); break;
        case O_IMUL: { i64 m = (i64)sx(get(&o[c->count - 2]), size) * (o[c->count - 1].kind == IMM ? o[c->count - 1].number : sx(get(&o[c->count - 1]), size));
            v = (u32)m; CF = OF = m != sx(v, size); set(&o[0], v); szp(v, size); break; }
        case O_IMUL1: case O_MUL:
            if (size == 4) { a = get(&o[0]); w = c->op == O_MUL ? (u64)r[0] * a : (u64)((i64)(i32)r[0] * (i32)a); r[0] = (u32)w; r[2] = (u32)(w >> 32); CF = OF = c->op == O_MUL ? r[2] != 0 : (i64)w != (i32)w; }
            else if (size == 1) { a = get(&o[0]); v = c->op == O_MUL ? (r[0] & 255) * a : (u32)((int8_t)r[0] * (int8_t)a); r[0] = r[0] & 0xffff0000 | v & 0xffff; }
            else STOP(ODD);
            break;
        case O_DIV: a = get(&o[0]); if (size == 4) { w = (u64)r[2] << 32 | r[0]; if (!a || w / a >> 32) STOP(DIVIDE); r[0] = (u32)(w / a); r[2] = (u32)(w % a); }
            else if (size == 1) { v = r[0] & 0xffff; if (!a || v / a > 255) STOP(DIVIDE); r[0] = r[0] & 0xffff0000 | v / a | v % a << 8; }
            else { v = r[2] << 16 | r[0] & 0xffff; if (!a || v / a > 65535) STOP(DIVIDE); r[0] = r[0] & 0xffff0000 | v / a; r[2] = r[2] & 0xffff0000 | v % a; }
            break;
        case O_IDIV: { a = get(&o[0]); if (size != 4) STOP(ODD); i64 m = (i64)((u64)r[2] << 32 | r[0]), d = (i32)a;
            if (!d || m == INT64_MIN || m / d != (i32)(m / d)) STOP(DIVIDE); r[0] = (u32)(m / d); r[2] = (u32)(m % d); break; }
        case O_CDQ: r[2] = (i32)r[0] >> 31; break;
        case O_CWD: r[2] = r[2] & 0xffff0000 | ((int16_t)r[0] >> 15 & 0xffff); break;
        case O_CWDE: r[0] = (int16_t)r[0]; break;
        case O_CBW: r[0] = r[0] & 0xffff0000 | (u32)(int8_t)r[0] & 0xffff; break;
        case O_XCHG: a = get(&o[0]); b = get(&o[1]); set(&o[0], b); set(&o[1], a); break;
        case O_SET: set(&o[0], holds(c->cond)); break;
        case O_JCC: k = holds(c->cond);
            if ((nturned || loops) && before_table(i)) {
                /* it can't get another answer, but the number can be another: case n of the table is asked for as n + 1 above the lowest 24 bits */
                for (int t = 0; t < nturned; t++) if ((turned[t] & 0xffffff) == questions && turned[t] >> 24 && i > 0 && (codes[i - 1].op == O_CMP || codes[i - 1].op == O_SUB)) {
                    set(&codes[i - 1].o[0], (turned[t] >> 24) - 1); k = 0;
                }
                questions++; goto asked_it;
            }
            for (int t = 0; t < nturned; t++) if (turned[t] == questions) k = !k;
            questions++;
            if (k && loops && c->own && (u32)o[0].number <= c->at && ++gone[side_now].back[i] > loops) k = 0;      /* a loop: enough */
            asked_it:
            if (c->own) {
                went[i] |= k ? 2 : 1; note(i, k ? 2 : 1);
                Ask *q = &now->asks[now->nasks < ASKS ? now->nasks++ : ASKS - 1];
                q->at = c->at; q->a = fa; q->b = fb; q->x = fx; q->y = fy; q->kind = fa_kind; q->taken = k; q->number = questions - 1;
            }
            if (k) pc = o[0].number;
            break;
        case O_JMP:
            if (o[0].kind == IMM && !c->rep) { pc = o[0].number; break; }          /* rep: to another function */
            if (o[0].kind == MEM && o[0].index >= 0 && c->own) {
                Ask *q = &now->asks[now->nasks < ASKS ? now->nasks++ : ASKS - 1];
                q->at = c->at; q->a = r[o[0].index]; q->b = 0; q->kind = 3; q->taken = 0; went[i] = 1; note(i, 1);
            }
            a = get(&o[0]);
            if (c->rep || (k = region_of(a)) < 0 || regions[k].kind != 3) { b = a; goto stub_tail; }
            pc = a; break;
        case O_CALL: {
            b = o[0].kind == IMM ? (u32)o[0].number : get(&o[0]);
            push(pc);
            stub_tail:;
            Known *n = known_of(b); int how = n->at ? n->how : 0, takes = n->at ? n->takes : -1, count = c->args;
            u32 sp = r[4] + 4;
            if (bad) break;
            if (b > own_low && b < own_high || b > 0x60000000 && b < 0x61000000) how = 1;  /* a part of the function itself */
            int texts = how == 2; if (how == 2) how = 0, k = -1; else k = region_of(b);
            if (how == 19) {                                         /* __EH_prolog: makes the frame for exceptions, with a handler in eax */
                u32 at = r[4]; a = rd(at, 4, 0);
                wr(at, 4, r[5], 0); r[5] = at; wr(at - 4, 4, -1, 0); wr(at - 8, 4, r[0], 0); wr(at - 12, 4, rd(FS, 4, 0), 0);
                r[4] = at - 12; wr(FS, 4, r[4], 0); r[0] = a; pc = a; break;
            }
            if (how >= 10 && how < 20) { model(how, sp); pc = pop(); break; }
            if (takes >= 0) count = takes / 4;
            if (count > 12) count = 12;
            if (how == 0 && k >= 0 && regions[k].kind == 3) {        /* one that gets a place in the frame has to be entered */
                for (k = 0; k < count; k++) if (in_frame(rd(sp + 4 * k, 4, 0))) how = 1;
                if (in_frame(r[1]) && n->takes != -7 && c->whole) how = 1;
            }
            if (how == 1) { pc = b; break; }
            if (now->nevents == EVENTS) STOP(FULL);
            { Event *e = &now->events[now->nevents]; e->target = b; e->count = how == 22 || how == 20 || how == 21 ? 2 : count; e->self = c->whole ? r[1] : 0; e->kind = how;
              for (k = 0; k < 12; k++) e->args[k] = k < e->count ? rd(sp + 4 * k, 4, 0) : 0; }
            close_segment(); now->events[now->nevents].first = now->nstores;
            { /* what lies in the frame where a parameter points to: as many bytes as another parameter says, or else a text or 4 bytes */
              Event *e = &now->events[now->nevents]; int m = 0;
              e->size = 0; memset(e->there, 255, 4);
              for (k = 0; k < e->count && k < 12; k++) if (!texts && e->args[k] >= 4 && e->args[k] <= INSIDE) e->size = e->args[k];
              for (k = 0; k < e->count && m < 4; k++) if (how < 20 && in_frame(e->args[k]) && e->args[k] >= r[4]) {
                  e->there[m] = k; e->sizes[m] = k < 12 && n ? n->size[k] : 0; for (int j = 0; j < INSIDE; j++) e->inside[m][j] = e->args[k] + j < (e->args[k] < TOP ? TOP - 4 : ABOVE) ? rd(e->args[k] + j, 1, 0) : 0;
                  m++; } }
            if (how >= 20) { model(how, sp); now->nevents++; epoch++; }
            else {
                r[0] = source(0); now->nevents++; epoch++;
                if (b == stops_at && seed % 4) { r[0] = r[2] = 0; fcount = 0; STOP(OK); }        /* error() doesn't come back */
                r[1] = hash(seed, 11, now->nevents); r[2] = hash(seed, 12, now->nevents);
                for (k = 0; k < nfloats; k++) if (floats[k] == b) fpush((float)((i32)(hash(seed, 13, now->nevents) % 20001) - 10000) / 64);
            }
            pc = pop();
            if (takes > 0) r[4] += takes; else if (takes < 0 && c->pops) r[4] += 4 * c->args;
            break; }
        case O_RET: pc = pop(); r[4] += o[0].kind == IMM ? o[0].number : 0; if (pc == BACK) STOP(OK); break;
        case O_LEAVE: r[4] = r[5]; r[5] = pop(); break;
        case O_MOVS: case O_STOS: case O_SCAS: case O_CMPS: case O_LODS: {
            int q = size, d = DF ? -q : q, cmp = c->op == O_SCAS || c->op == O_CMPS;
            while (!c->rep || r[1]) {
                if (c->rep) { r[1]--; if (++now->steps > limit) STOP(LIMIT); if (used > CELLS / 2) STOP(FULL); }
                Operand s = { MEM, q, 0, 0, 6, -1, 1, 0, 0 }, t = { MEM, q, 0, 0, 7, -1, 1, 0, 0 };
                if (c->op == O_MOVS) { u32 p = place(&s, 0), z = place(&t, 1); if (bad) break; Cell *y = cell(p >> 2, 0); u8 fl = y->fl; wr(z, q, rd(p, q, 0), q == 4 ? fl : 0); }
                else if (c->op == O_STOS) wr(place(&t, 1), q, r[0], 0);
                else if (c->op == O_LODS) { v = rd(place(&s, 0), q, 0); r[0] = q == 4 ? v : r[0] & ~((1u << 8 * q) - 1) | v; }
                else { a = c->op == O_SCAS ? zx(r[0], q) : rd(place(&s, 0), q, 0); b = rd(place(&t, 0), q, 0); v = zx(a - b, q); CF = a < b; OF = ((a ^ b) & (a ^ v)) >> 8 * q - 1 & 1; szp(v, q); asked(0, sx(a, q), sx(b, q)); }
                if (bad) break;
                if (c->op != O_SCAS && c->op != O_STOS) r[6] += d;
                if (c->op != O_LODS) r[7] += d;
                if (!c->rep) break;
                if (cmp && ZF != (c->rep == 1)) break;
            }
            break; }
        case O_NOP: break;
        case O_STD: DF = 1; break; case O_CLD: DF = 0; break; case O_STC: CF = 1; break; case O_CLC: CF = 0; break; case O_CMC: CF ^= 1; break;
        case O_SAHF: a = r[0] >> 8; CF = a & 1; PF = a >> 2 & 1; ZF = a >> 6 & 1; SF = a >> 7 & 1; break;
        case O_PUSHFD: push(CF | PF << 2 | ZF << 6 | SF << 7 | DF << 10 | OF << 11); break;
        case O_POPFD: a = pop(); CF = a & 1; PF = a >> 2 & 1; ZF = a >> 6 & 1; SF = a >> 7 & 1; DF = a >> 10 & 1; OF = a >> 11 & 1; break;
        case O_BT: b = get(&o[1]); a = o[0].kind == MEM ? rd(place(&o[0], 0) + ((i32)b >> 5) * 4, 4, 0) : get(&o[0]); CF = a >> (b & 31) & 1; break;
        case O_BTS: { b = get(&o[1]); if (o[0].kind == MEM) { u32 at = place(&o[0], 1) + ((i32)b >> 5) * 4; a = rd(at, 4, 0); CF = a >> (b & 31) & 1; wr(at, 4, a | 1u << (b & 31), 0); }
            else { a = get(&o[0]); CF = a >> (b & 31) & 1; set(&o[0], a | 1u << (b & 31)); } break; }
        case O_FLD: fpush(fget(&o[0], 0)); break;
        case O_FILD: fpush(fget(&o[0], 1)); break;
        case O_FLDC: fpush(o[0].number == 0 ? 0 : o[0].number == 1 ? 1 : o[0].number == 2 ? M_PIl : o[0].number == 3 ? M_LN2l : o[0].number == 4 ? M_LOG2El : o[0].number == 5 ? log2l(10) : log10l(2)); break;
        case O_FST: fput(&o[0], st(0)); if (c->pops) fpop(); break;
        case O_FIST: { i64 m = toward(st(0), (fpu_word >> 10 & 3) == 3); real q = st(0); if (fabsl(q * 2 - nearbyintl(q * 2)) < 1e-6L) now->rounded = 1; a = place(&o[0], 1);
            if (size == 8) { wr(a, 4, (u32)m, 0); wr(a + 4, 4, (u32)(m >> 32), 0); } else wr(a, size, m == (i32)m ? (u32)m : 0x80000000u, 0);
            if (c->pops) fpop(); break; }
        case O_FADD: case O_FSUB: case O_FSUBR: case O_FMUL: case O_FDIV: case O_FDIVR: {
            /* one operand: st(0) with it; two: the first with the second */
            real x, y, z; int to = 0;
            if (c->count == 2) { to = o[0].reg; x = st(to); y = st(o[1].reg); } else { x = st(0); y = fget(&o[0], c->whole); }
            z = c->op == O_FADD ? x + y : c->op == O_FSUB ? x - y : c->op == O_FSUBR ? y - x : c->op == O_FMUL ? x * y : c->op == O_FDIV ? x / y : y / x;
            f[ftop + to & 7] = rounded(z); if (c->pops) fpop(); break; }
        case O_FCOM: case O_FTST: { real x = st(0), y = c->op == O_FTST ? 0 : c->count ? fget(&o[c->count - 1], c->whole) : st(1);
            fa_kind = 2; fx = (double)x; fy = (double)y; fpu_word = fpu_word & 0xffff | (u32)(isnan(x) || isnan(y) ? 0x45 : x < y ? 1 : x == y ? 0x40 : 0) << 24;
            if (x != y && fabsl(x - y) <= 1e-6L * (fabsl(x) + fabsl(y))) now->rounded = 1;
            for (k = c->pops; k > 0; k--) fpop();
            break; }
        case O_FNSTSW: set(&o[0], fpu_word >> 16); break;
        case O_FNSTCW: wr(place(&o[0], 1), 2, fpu_word & 0xffff, 0); break;
        case O_FLDCW: fpu_word = fpu_word & 0xffff0000 | rd(place(&o[0], 0), 2, 0); break;
        case O_FXCH: { k = c->count ? o[c->count - 1].reg : 1; real x = st(0); f[ftop] = st(k); f[ftop + k & 7] = x; break; }
        case O_FCHS: f[ftop] = -f[ftop]; break; case O_FABS: f[ftop] = fabsl(f[ftop]); break;
        case O_FSQRT: f[ftop] = rounded(sqrtl(f[ftop])); break; case O_FSIN: f[ftop] = sinl(f[ftop]); break; case O_FCOS: f[ftop] = cosl(f[ftop]); break;
        case O_FSINCOS: { real x = fpop(); fpush(sinl(x)); fpush(cosl(x)); break; }
        case O_FPTAN: { real x = fpop(); fpush(tanl(x)); fpush(1); break; }
        case O_FPATAN: { real x = fpop(), y = fpop(); fpush(atan2l(y, x)); break; }
        case O_FRNDINT: f[ftop] = nearbyintl(f[ftop]); break;
        case O_FYL2X: { real x = fpop(), y = fpop(); fpush(y * log2l(x)); break; }
        case O_FSCALE: f[ftop] = ldexpl(f[ftop], (int)fmaxl(-9999, fminl(9999, st(1)))); break;
        case O_F2XM1: f[ftop] = expm1l(f[ftop] * M_LN2l); break;
        case O_FPREM: f[ftop] = fmodl(f[ftop], st(1)); fpu_word &= ~0x04000000u; break;
        case O_FFREE: break;
        default: STOP(ODD);
        }
        if (bad) STOP(WILD);
        if (r[4] < FRAME + 0x1000) STOP(FULL);
    }
done:
    now->eax = r[0]; now->edx = r[2]; now->result = fcount ? (double)st(0) : 0; now->wild_at = now->last;
    if (now->status == OK) close_segment();
    return now->status;
}

/* ---- both together */

typedef struct { int kind, event, n; u32 key, a, b; } Found;      /* 1 a store, 2 which function, 3 a parameter, 4 more calls, 5 the result, 6 the end */
typedef struct { u32 key, value, gen; int epoch; u8 fl; } Kept;
static Kept *kept[2]; static u32 kept_gen;

static Kept *kept_at(int s, u32 key)
{
    u32 h = key * 2654435761u >> 12;
    while (kept[s][h].gen == kept_gen && kept[s][h].key != key) h = h + 1 & (1 << 20) - 1;
    return &kept[s][h];
}
static u32 value_at(int s, u32 key, int e, u8 *fl)
{
    Kept *k = kept_at(s, key); u32 v = version_of(key, e); int q = region_of(key << 2);
    if (q >= 0 && !(regions[q].kind == 1 && changeable(key))) v = 0;
    if (k->gen == kept_gen && (int)v <= k->epoch) { *fl = k->fl; return k->value; }
    *fl = 0; return first_value(key, v, 0, 0);
}
/* the frame may have places of code in it */
static int both_code(u32 a, u32 b) { int p = region_of(a), q = region_of(b); return p >= 0 && q >= 0 && regions[p].kind == 3 && regions[q].kind == 3; }
static int near_enough(u32 a, u32 b, u8 fl)
{
    float x, y;
    if (fl == 1) { memcpy(&x, &a, 4); memcpy(&y, &b, 4); return x == y || isnan(x) && isnan(y) || fabsf(x - y) <= 1e-4f * (fabsf(x) + fabsf(y)) || fabsf(x - y) < 1e-6f; }
    if (fl == 2) return 1;
    if (fl == 3) return a - b + 1 <= 2;
    return 0;
}

/* Fills in what is different: at most `most`. rough: how many values differ only by the rounding */
int compare(Found *out, int most, int result, int *rough)
{
    Run *a = &runs[0], *b = &runs[1]; int n = 0, e, i; u8 p, q;
    if (!kept[0]) kept[0] = calloc(1 << 20, sizeof(Kept)), kept[1] = calloc(1 << 20, sizeof(Kept));
    kept_gen++; *rough = 0; now = a;
#define FOUND(...) do { if (n < most) out[n] = (Found){ __VA_ARGS__ }; n++; } while (0)
    int both = a->nevents < b->nevents ? a->nevents : b->nevents, whole = a->status == OK && b->status == OK;
    if (a->left || b->left) whole = 0;
    for (e = 0; e < both + whole; e++) {
        u32 first[2], end[2];
        for (i = 0; i < 2; i++) {
            Run *z = &runs[i];
            first[i] = e ? z->events[e - 1].first : 0; end[i] = e < z->nevents ? z->events[e].first : (u32)z->nstores;
            for (u32 k = first[i]; k < end[i]; k++) { Store *s = &z->stores[k]; Kept *t = kept_at(i, s->key); *t = (Kept){ s->key, s->value, kept_gen, e, s->fl }; }
        }
        for (i = 0; i < 2; i++) for (u32 k = first[i]; k < end[i]; k++) {
            u32 key = runs[i].stores[k].key, x = value_at(0, key, e, &p), y = value_at(1, key, e, &q);
            if (x == y || i && runs[0].nstores && 0) continue;
            if (both_code(x, y)) continue;
            if (near_enough(x, y, p > q ? p : q) || same_text(x, y)) { ++*rough; continue; }
            FOUND(1, e, 0, key, x, y);
        }
        if (n) return n;                                  /* what follows from it is of no interest */
        if (e >= both) break;
        Event *s = &a->events[e], *t = &b->events[e];
        if (s->target != t->target) { FOUND(2, e, 0, 0, s->target, t->target); return n; }
        int count = s->count < 0 ? t->count : t->count < 0 ? s->count : s->count < t->count ? s->count : t->count;
        for (i = 0; i < count; i++) if (s->args[i] != t->args[i] && !(in_frame(s->args[i]) && in_frame(t->args[i])) && !both_code(s->args[i], t->args[i]) && !same_text(s->args[i], t->args[i])) {
            if (near_enough(s->args[i], t->args[i], 1) && (s->args[i] & 0x7f800000) > 0x30000000 && (s->args[i] & 0x7f800000) < 0x50000000) { ++*rough; continue; }
            FOUND(3, e, i, s->target, s->args[i], t->args[i]);
        }
        for (i = 0; i < 4 && !n; i++) if (s->there[i] < 12 && s->there[i] == t->there[i]) {
            int size = s->sizes[i] ? s->sizes[i] : s->size && s->size == t->size ? s->size : 0, j, k;
            if (!size) { for (j = 0; j < INSIDE && s->inside[i][j] == t->inside[i][j] && s->inside[i][j]; j++) ; if (j == INSIDE || s->inside[i][j] == t->inside[i][j]) continue; size = 4; }
            for (j = 0; j < size; j += 4) {
                u32 x = 0, y = 0; memcpy(&x, s->inside[i] + j, size - j < 4 ? size - j : 4); memcpy(&y, t->inside[i] + j, size - j < 4 ? size - j : 4);
                if (x == y || same_text(x, y) || in_frame(x) && in_frame(y) || both_code(x, y)) continue;
                if (near_enough(x, y, 1) && (x & 0x7f800000) > 0x30000000 && (x & 0x7f800000) < 0x50000000) { ++*rough; continue; }
                FOUND(7, e, s->there[i] * 1000 + j, s->target, x, y);
            }
        }
        if (n) return n;
        if (s->self != t->self && s->self && t->self && !(in_frame(s->self) && in_frame(t->self)) && !both_code(s->self, t->self)) FOUND(3, e, -1, s->target, s->self, t->self);
        if (n) return n;
    }
    if (whole && a->nevents != b->nevents) FOUND(4, both, 0, 0, a->nevents, b->nevents);
    if (whole && !n) {
        if (result == 1 && a->eax != b->eax && !(in_frame(a->eax) && in_frame(b->eax)) && !same_text(a->eax, b->eax)) FOUND(5, 0, 0, 0, a->eax, b->eax);
        if (result == 3 && (a->eax ^ b->eax) & 0xff) FOUND(5, 0, 0, 0, a->eax, b->eax);
        if (result == 4 && (a->eax ^ b->eax) & 0xffff) FOUND(5, 0, 0, 0, a->eax, b->eax);
        if (result == 2 && a->result != b->result && !(fabs(a->result - b->result) <= 1e-4 * (fabs(a->result) + fabs(b->result)) + 1e-9) && !(isnan(a->result) && isnan(b->result))) FOUND(5, 0, 0, 0, 0, 0);
    }
    if (whole && !n) for (i = 0; i < 2; i++) for (e = 0; e < gone[i].n; e++) compared[gone[i].at[e]] |= gone[i].way[gone[i].at[e]];
    if (!whole && (a->status == DIVIDE) != (b->status == DIVIDE) && a->status != LIMIT && b->status != LIMIT && a->status != WILD && b->status != WILD) FOUND(6, both, 0, 0, a->status, b->status);
    return n;
}

void set_turned(u32 *at, int n, int most) { loops = most; nturned = n > 64 ? 64 : n; memcpy(turned, at, nturned * 4); }
