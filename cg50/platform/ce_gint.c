/* The CE toolchain API FlowCE needs, on the fx-CG50 with gint (declared in compat/ce_compat.h).
   First pass: enough to link and boot; the TI-OS variables are stubs, appvars live in RAM. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/rtc.h>
#include <gint/clock.h>
#include <gint/gint.h>
#include <stdlib.h>
#include <string.h>
#include "ce_compat.h"

/* ---- the screen: 8 bpp shadow buffer + palette, as the CE's LCD in 8 bpp mode ---- */
uint8_t cg50_lcd_ram[LCD_SIZE];
uint16_t cg50_lcd_palette[256];
uint32_t cg50_lcd_control;
uint8_t cg50_backlight;

/* The shadow screen is the display's size (396x224, compat/ce_compat.h). The palette is in the CE's 1555 format (x RRRRR GGGGG BBBBB). */
void cg50_flush(void)
{
  uint16_t lut[256];
  for (int i = 0; i < 256; ++i) {
    unsigned c = cg50_lcd_palette[i];
    unsigned r = (c >> 10) & 31, g = (c >> 5) & 31, b = c & 31;
    lut[i] = (r << 11) | (g << 6) | ((g >> 4) << 5) | b;
  }
  _Static_assert(LCD_WIDTH == DWIDTH && LCD_HEIGHT == DHEIGHT, "shadow screen = display");
  const uint8_t * src = cg50_lcd_ram;
  uint16_t * dst = gint_vram;
  for (int i = 0; i < DWIDTH * DHEIGHT; ++i) dst[i] = lut[src[i]];
  dupdate();
}
void boot_ClearVRAM(void) { memset(cg50_lcd_ram, 255, LCD_SIZE); }

/* ---- the keyboard: CG50 keys as TI scan codes (k_csdk.c's getkey translates those) ---- */
static const struct { uint8_t key, sk; } keymap[] = {
  {KEY_F1, sk_Yequ}, {KEY_F2, sk_Window}, {KEY_F3, sk_Zoom}, {KEY_F4, sk_Trace},
  {KEY_F5, sk_Graph}, {KEY_F6, sk_Mode},
  {KEY_SHIFT, sk_2nd}, {KEY_OPTN, sk_Math}, {KEY_VARS, sk_Vars}, {KEY_ALPHA, sk_Alpha},
  {KEY_UP, sk_Up}, {KEY_DOWN, sk_Down}, {KEY_LEFT, sk_Left}, {KEY_RIGHT, sk_Right},
  {KEY_SQUARE, sk_Square}, {KEY_POWER, sk_Power}, {KEY_EXIT, sk_Clear}, {KEY_ACON, sk_Clear},
  {KEY_XOT, sk_GraphVar}, {KEY_LOG, sk_Log}, {KEY_LN, sk_Ln},
  {KEY_SIN, sk_Sin}, {KEY_COS, sk_Cos}, {KEY_TAN, sk_Tan},
  {KEY_FD, sk_TglExact}, {KEY_LEFTP, sk_LParen}, {KEY_RIGHTP, sk_RParen},
  {KEY_COMMA, sk_Comma}, {KEY_ARROW, sk_Store}, {KEY_DEL, sk_Del},
  {KEY_7, sk_7}, {KEY_8, sk_8}, {KEY_9, sk_9}, {KEY_4, sk_4}, {KEY_5, sk_5}, {KEY_6, sk_6},
  {KEY_1, sk_1}, {KEY_2, sk_2}, {KEY_3, sk_3}, {KEY_0, sk_0},
  {KEY_MUL, sk_Mul}, {KEY_DIV, sk_Div}, {KEY_ADD, sk_Add}, {KEY_SUB, sk_Sub},
  {KEY_DOT, sk_DecPnt}, {KEY_NEG, sk_Chs}, {KEY_EXE, sk_Enter},
};
static int to_sk(int key)
{
  for (unsigned i = 0; i < sizeof keymap / sizeof *keymap; ++i)
    if (keymap[i].key == key) return keymap[i].sk;
  return 0;
}

/* keys typed while giac computes: control_c() reads the queue (AC/ON or EXIT stop), the
   others wait here for the next os_GetCSC */
static uint8_t pending[16];
static int npending;
static int brk;

/* the next key press, 0 if none; MENU goes to the OS main menu and comes back */
static int next_press(void)
{
  key_event_t e;
  while ((e = pollevent()).type != KEYEV_NONE) {
    if (e.type != KEYEV_DOWN) continue;
    if (e.key == KEY_MENU) { gint_osmenu(); cg50_flush(); continue; }
    return e.key;
  }
  return 0;
}
sk_key_t os_GetCSC(void)
{
  if (npending) {
    int k = pending[0];
    memmove(pending, pending + 1, --npending);
    return k;
  }
  for (int k; (k = next_press());)
    if ((k = to_sk(k))) return k;
  return 0;
}
int cg50_kb_on(void) { return 0; } /* TI's ON (power, break): AC/ON is CLEAR in getkey */
int cg50_break(void)
{
  for (int k; (k = next_press());) {
    if (k == KEY_ACON || k == KEY_EXIT) brk = 1;
    else if ((k = to_sk(k)) && npending < (int)sizeof pending) pending[npending++] = k;
  }
  int b = brk; brk = 0;
  return b;
}

/* held keys as the CE's keypad rows (focus_graph.cc's hold): row 7 down 1, left 2, right 4, up 8;
   row 6 + 2, - 4 */
void cg50_kb_scan(void) { clearevents(); }
unsigned cg50_kb_row(int g)
{
  if (g == 7)
    return !!keydown(KEY_DOWN) | !!keydown(KEY_LEFT) << 1 | !!keydown(KEY_RIGHT) << 2 | !!keydown(KEY_UP) << 3;
  if (g == 6) return !!keydown(KEY_ADD) << 1 | !!keydown(KEY_SUB) << 2;
  return 0;
}

/* ---- time ---- */
void msleep(uint16_t ms) { sleep_us(ms * 1000ull); }
int cg50_rtc(int field)
{
  rtc_time_t t;
  rtc_get_time(&t);
  switch (field) {
  case 0: return t.seconds;
  case 1: return t.minutes;
  case 2: return t.hours;
  default: return t.month_day;
  }
}
void boot_GetDate(uint8_t * day, uint8_t * month, uint16_t * year)
{
  rtc_time_t t; rtc_get_time(&t);
  *day = t.month_day; *month = t.month + 1; *year = t.year;
}
void boot_SetDate(uint8_t day, uint8_t month, uint16_t year) { (void)day; (void)month; (void)year; }
void boot_SetTime(uint8_t s, uint8_t m, uint8_t h)
{
  rtc_time_t t; rtc_get_time(&t);
  t.seconds = s; t.minutes = m; t.hours = h;
  rtc_set_time(&t);
}
uint8_t boot_GetBatteryStatus(void) { return 4; } /* TODO */
void boot_TurnOff(void) {}
void boot_TurnOn(void) {}

/* ---- TI-OS flags: the angle unit only ---- */
static int degrees;
void os_SetFlag(int group, int bit) { (void)group; (void)bit; degrees = 1; }
void os_ResetFlag(int group, int bit) { (void)group; (void)bit; degrees = 0; }
int os_TestFlag(int group, int bit) { (void)group; (void)bit; return degrees; }

/* ---- appvars, in RAM ---- */
#define NVARS 24
static struct { char name[9]; var_t * v; } vars[NVARS];
static int find(const char * name)
{
  for (int i = 0; i < NVARS; ++i)
    if (vars[i].v && !strncmp(vars[i].name, name, 8)) return i;
  return -1;
}
var_t * os_GetAppVarData(const char * name, int * archived)
{
  if (archived) *archived = 0;
  int i = find(name);
  return i < 0 ? NULL : vars[i].v;
}
int os_DelAppVar(const char * name)
{
  int i = find(name);
  if (i < 0) return 0;
  free(vars[i].v); vars[i].v = NULL;
  return 1;
}
var_t * os_CreateAppVar(const char * name, uint16_t size)
{
  os_DelAppVar(name);
  for (int i = 0; i < NVARS; ++i)
    if (!vars[i].v) {
      var_t * v = malloc(sizeof(uint16_t) + size + 1);
      if (!v) return NULL;
      v->size = size;
      strncpy(vars[i].name, name, 8); vars[i].name[8] = 0;
      return vars[i].v = v;
    }
  return NULL;
}
void * os_GetSymTablePtr(void) { return NULL; }
void * os_NextSymEntry(void * e, uint24_t * t, uint24_t * l, char * n, void ** d)
{ (void)e; (void)t; (void)l; (void)n; (void)d; return NULL; }
/* read_file copies a file here to add its final 0 */
static char memchk_area[16384];
size_t os_MemChk(void ** free_) { *free_ = memchk_area; return sizeof memchk_area; }

/* ---- TI reals (FlowCE's decimal -> fraction, TI-OS variables): a double inside ---- */
static double rd(const real_t * r) { double d; memcpy(&d, r, sizeof d); return d; }
static real_t rw(double d) { real_t r; memset(&r, 0, sizeof r); memcpy(&r, &d, sizeof d); return r; }
float os_RealToFloat(const real_t * a) { return rd(a); }
real_t os_FloatToReal(float a) { return rw(a); }
real_t os_Int24ToReal(int a) { return rw(a); }
real_t os_RealCopy(const real_t * a) { return *a; }
real_t os_RealSub(const real_t * a, const real_t * b) { return rw(rd(a) - rd(b)); }
real_t os_RealMul(const real_t * a, const real_t * b) { return rw(rd(a) * rd(b)); }
real_t os_RealInv(const real_t * a) { return rw(1 / rd(a)); }
int os_RealToStr(char * res, const real_t * a, int8_t maxl, uint8_t mode, int8_t digits)
{ (void)mode; (void)digits; return snprintf(res, maxl > 0 ? maxl + 1 : 24, "%.10g", rd(a)); }
equ_t * os_GetEquationData(const char * n, int * a) { (void)n; if (a) *a = 0; return NULL; }
int os_CreateEquation(const char * n, const equ_t * d) { (void)n; (void)d; return 1; }
int os_GetMatrixDims(const char * n, int * r, int * c) { (void)n; *r = *c = 0; return 1; }
int os_SetMatrixDims(const char * n, int r, int c) { (void)n; (void)r; (void)c; return 1; }
int os_GetMatrixElement(const char * n, int r, int c, real_t * v) { (void)n; (void)r; (void)c; (void)v; return 1; }
int os_SetMatrixElement(const char * n, int r, int c, const real_t * v) { (void)n; (void)r; (void)c; (void)v; return 1; }

/* ---- allocator_custom.c's out-of-memory hooks (TODO: a reserve around gint's malloc) ---- */
void * oom_reserve;
volatile char oom_hit, oom_soft;
