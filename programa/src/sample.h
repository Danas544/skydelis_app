/* sample.h - what the files share */
#pragma once
#include <ihu/ihu.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned int u32;
typedef unsigned char u8;

/* a line in the log, with the seconds since the unit started in front */
#define LOG(f, ...) ihu_log(L"%u.%u " f, GetTickCount() / 1000u, GetTickCount() / 100u % 10u, ##__VA_ARGS__)

/* main.cpp */
extern wchar_t g_scenes[300];                        /* "\HDD3\Qt\0x00000072\app\qml\scenes\" */
extern wchar_t g_data[300];                          /* "\HDD3\Qt\0x00000072\data\" */
HANDLE dll_load(const wchar_t *name);
void *dll_function(HANDLE dll, const char *name);    /* with a line in the log if it is not there */
int picture_load(const wchar_t *path, u32 *to, int w, int h);      /* a PNG of exactly this size, 0xFFRRGGBB. 0: not read */
int keep(const wchar_t *path, const void *what, DWORD n);       /* 1: all of it is on the disk */

/* display.c: the driver display */
enum { W = 640, H = 480 };
extern u32 display_sheet[W * H];                     /* what is to be shown is drawn here */
void display_changed(int row, int rows);             /* these rows of it are new */
int display_put(void);                               /* 1: the driver display shows it. 0: it does not work, and all is put back */
void display_close(void);                            /* the car's own map is back */
void display_repair(void);                           /* at the start: what a run that died has left on the display */
void display_crash(void);                            /* from the crash handler, on any thread */
extern const wchar_t *volatile display_note;         /* why it did not work */

/* show.c: the thread that shows what is chosen */
void show_start(void);
void show_ask(int what);                             /* 1 to 4: a look; 0: nothing, the car's own map */
void show_colours(int tone);
int show_allowed(void);                              /* asked last of all before the display is changed: does it still stand, is it still wanted */
void show_end(void);
extern volatile int show_now, show_drives, show_tone, show_busy;      /* what is on the driver display; the car drives; the colours; there is something to put back */
#ifdef __cplusplus
}
#endif
