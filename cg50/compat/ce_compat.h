/* The CE C toolchain API that FlowCE uses outside its platform files (k_csdk.c, graphic.c,
   allocator_custom.c, which the CG50 build replaces), provided on the fx-CG50 (gint).
   The screen: FlowCE draws 8 bpp palette indices into lcd_Ram (320x240, then uses the rest of the
   CE's 153600-byte VRAM as memory) and sets colors in lcd_Palette; sync_screen() converts that
   shadow buffer to the CG50's 16 bpp VRAM. TI-OS variables (equations, matrices, appvars, the
   real_t floats) have no CG50 counterpart: the stubs report "not found". */
#ifndef CG50_CE_COMPAT_H
#define CG50_CE_COMPAT_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif

/* sys/lcd.h */
#define LCD_WIDTH 396  /* the CG50's display; the CE's is 320x240 */
#define LCD_HEIGHT 224
#define LCD_SIZE (LCD_WIDTH * LCD_HEIGHT * 2)
extern uint8_t cg50_lcd_ram[LCD_SIZE];
extern uint16_t cg50_lcd_palette[256];
extern uint32_t cg50_lcd_control;
extern uint8_t cg50_backlight;
#define lcd_Ram ((void *)cg50_lcd_ram)
#define lcd_Palette (cg50_lcd_palette)
#define lcd_Control cg50_lcd_control
#define lcd_BacklightLevel cg50_backlight

/* sys/rtc.h: read from the CG50's RTC */
int cg50_rtc(int field); /* 0 s, 1 min, 2 h, 3 days */
#define rtc_Seconds cg50_rtc(0)
#define rtc_Minutes cg50_rtc(1)
#define rtc_Hours cg50_rtc(2)
#define rtc_Days cg50_rtc(3)

/* sys/power.h */
uint8_t boot_GetBatteryStatus(void); /* 0-4 */

/* ti/sprintf.h */
#define boot_sprintf sprintf

/* ti/getcsc.h: FlowCE's own code only mentions it in comments */
typedef uint8_t sk_key_t;
sk_key_t os_GetCSC(void);

/* ti/real.h, ti/vars.h */
typedef struct { int8_t sign, exp; uint8_t mant[7]; } real_t;
typedef struct { uint16_t len; char data[1]; } equ_t;
typedef struct { uint16_t size; uint8_t data[1]; } var_t;
float os_RealToFloat(const real_t * arg);
real_t os_FloatToReal(float arg);
real_t os_RealCopy(const real_t * src);
real_t os_RealSub(const real_t * a, const real_t * b);
real_t os_RealMul(const real_t * a, const real_t * b);
real_t os_RealInv(const real_t * a);
real_t os_Int24ToReal(int arg);
int os_RealToStr(char * result, const real_t * arg, int8_t maxLength, uint8_t mode, int8_t digits);
equ_t * os_GetEquationData(const char * name, int * archived);
int os_CreateEquation(const char * name, const equ_t * data);
var_t * os_GetAppVarData(const char * name, int * archived);
#define OS_VAR_MAT_A "\x5C\x00"
#define OS_VAR_MAT_B "\x5C\x01"
#define OS_VAR_MAT_C "\x5C\x02"
#define OS_VAR_MAT_D "\x5C\x03"
#define OS_VAR_MAT_E "\x5C\x04"
#define OS_VAR_MAT_F "\x5C\x05"
#define OS_VAR_MAT_G "\x5C\x06"
#define OS_VAR_MAT_H "\x5C\x07"
#define OS_VAR_MAT_I "\x5C\x08"
#define OS_VAR_MAT_J "\x5C\x09"
int os_GetMatrixDims(const char * name, int * rows, int * cols);
int os_SetMatrixDims(const char * name, int rows, int cols);
int os_GetMatrixElement(const char * name, int row, int col, real_t * value);
int os_SetMatrixElement(const char * name, int row, int col, const real_t * value);

/* ti/getcsc.h: the scan codes are only compared with each other (k_csdk.c's getkey), so these
   are arbitrary distinct values; ce_gint.c maps the CG50 keys to them. */
enum {
  sk_Down = 1, sk_Left, sk_Right, sk_Up, sk_Enter, sk_2nd, sk_Alpha, sk_Mode, sk_Del, sk_Clear,
  sk_Add, sk_Sub, sk_Mul, sk_Div, sk_Power, sk_Chs, sk_DecPnt, sk_Comma, sk_LParen, sk_RParen,
  sk_0, sk_1, sk_2, sk_3, sk_4, sk_5, sk_6, sk_7, sk_8, sk_9,
  sk_Yequ, sk_Window, sk_Zoom, sk_Trace, sk_Graph, sk_GraphVar, sk_Stat, sk_Math, sk_Matrix,
  sk_Prgm, sk_Vars, sk_Apps, sk_Sin, sk_Cos, sk_Tan, sk_Square, sk_Log, sk_Ln, sk_Store,
  sk_Recip, sk_TglExact, sk_Trig, sk_Resol, sk_Frac
};
/* the French keyboard names k_csdk.c uses */
#define sk_Fx sk_Yequ
#define sk_Fenetre sk_Window
#define sk_Annul sk_Clear
#define sk_Matrice sk_Matrix

/* ti/flags.h: only the angle unit */
#define TRIG 0
#define DEGREES 2
void os_SetFlag(int group, int bit);
void os_ResetFlag(int group, int bit);
int os_TestFlag(int group, int bit);

/* sys/timers.h, sys/power.h, boot calls */
void msleep(uint16_t ms);
void boot_TurnOff(void);
void boot_TurnOn(void);
void boot_ClearVRAM(void);
void boot_GetDate(uint8_t * day, uint8_t * month, uint16_t * year);
void boot_SetDate(uint8_t day, uint8_t month, uint16_t year);
void boot_SetTime(uint8_t seconds, uint8_t minutes, uint8_t hours);

/* appvars: k_csdk.c's file I/O. In RAM for now (lost when the add-in exits). */
typedef uint32_t uint24_t;
var_t * os_CreateAppVar(const char * name, uint16_t size);
int os_DelAppVar(const char * name);
void * os_GetSymTablePtr(void);
void * os_NextSymEntry(void * entry, uint24_t * type, uint24_t * nameLength, char * name, void ** data);
size_t os_MemChk(void ** free);

/* the CG50 side (platform/ce_gint.c) */
int cg50_kb_on(void);        /* AC/ON is down: TI's ON, the break key */
void cg50_flush(void);       /* the 8 bpp shadow screen to the display */

#ifdef __cplusplus
}
#endif
#endif
