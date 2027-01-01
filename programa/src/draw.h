/* draw.h - the picture of the driver display. Plain C: the same code draws it on the unit and on a PC */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
enum { LOOKS = 4, TONES = 5, USES = 8, NONE = -9999999 };
typedef struct {                                       /* all int, so that a PC's Python can fill it; -1 is not known */
  int year, month, day, weekday, hour, minute;         /* weekday 0: Sunday */
  int range;                                           /* km on this tank, as the car says */
  int average;                                         /* tenths of a litre for 100 km, as the car says */
  int book;                                            /* 1: the car's book has told something */
  int oil_km, oil_day, oil_part;                       /* km left, NONE: not by km; the day it is due, 0: not by days; how much of it is used, in thousandths */
  int ta, insurance;                                   /* days since 1970 */
  int uses[USES];                                      /* litres from full tank to full tank, tenths, the newest first */
  int price, metres, east, north, diesel, minutes;     /* the cheapest fuel: thousandths of a euro, where, how long ago, -1: not known */
  char name[52];
} facts;
/* 640 x 480, 0xFFRRGGBB. scene: the landscape of this tone in the same size, 0: a plain ground instead */
void draw_picture(unsigned *to, int look, int tone, const facts *f, const unsigned *scene);
const char *draw_scene(int tone);                     /* its file, without .png */
int draw_today(const facts *f);                       /* as days since 1970 */
void draw_sun(const facts *f, int *up, int *down);    /* minutes of the day, Lithuanian time, in the middle of the country */
void facts_read(facts *f, int all);                   /* facts.c, only on the unit */
#ifdef __cplusplus
}
#endif
