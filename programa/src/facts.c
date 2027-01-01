/* facts.c - what the picture tells: the clock, the car's own numbers, and the two small files that Kuras LT and Knygelė leave in
 * their own folders. Everything is only read. */
#include "sample.h"
#include "draw.h"

typedef struct { unsigned short year, month, weekday, day, hour, minute, second, ms; } clock_;

static char text[4096];

static int number(const char *key, int or)             /* "key":123 in a flat file of ours */
{
  for (const char *p = text; *p; p++) if (*p == '"') {
    const char *k = key, *q = p + 1; int v = 0, minus;
    while (*k && *q == *k) q++, k++;
    if (*k || q[0] != '"' || q[1] != ':') continue;
    q += 2; minus = *q == '-'; q += minus;
    if (*q < '0' || *q > '9') return or;
    for (; *q >= '0' && *q <= '9'; q++) { if (v > 200000000) return or; v = v * 10 + *q - '0'; }
    return minus ? -v : v;
  }
  return or;
}

static void name_of(char *to, int cap)
{
  static const char KEY[] = "\"name\":\"";
  int n = 0;
  for (const char *p = text; *p; p++) {
    int i = 0;
    while (KEY[i] && p[i] == KEY[i]) i++;
    if (KEY[i]) continue;
    for (p += i; *p && *p != '"' && n < cap - 1; p++) { if (*p == '\\' && p[1]) p++; to[n++] = *p; }
    break;
  }
  if (n == cap - 1) { while (n && ((unsigned char)to[n - 1] & 0xC0) == 0x80) n--; if (n && ((unsigned char)to[n - 1] & 0xC0) == 0xC0) n--; }      /* no half a letter at the end */
  to[n] = 0;
}

/* 1: read, 0: there is none, -1: it cannot be read just now. The folder of another app lies beside ours */
static int read_of(const wchar_t *id)
{
  wchar_t path[320];
  DWORD got = 0;
  int n = 0, cut = 0;
  for (; g_data[n] && n < 250; n++) path[n] = g_data[n];
  for (; n > 0 && cut < 3; ) if (path[--n] == L'\\') cut++;      /* \HDD3\Qt\0x00000072\data\ : up to and with "Qt" */
  path[n] = 0;
  wsprintfW(path + n, L"\\%s\\data\\share.json", id);
  text[0] = 0;
  HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) return ihu_file_exists(path) ? -1 : 0;      /* being written just now, or not there */
  if (!ReadFile(h, text, sizeof text - 1, &got, 0)) got = 0;
  CloseHandle(h);
  text[got] = 0;
  return number("v", 0) == 1 ? 1 : -1;
}
static int within(const char *key, int or, int least, int most) { int v = number(key, or); return v < least || v > most ? or : v; }

/* ---- the car's own numbers. QVICIFCarSignal::GetInfo gives 40 bytes: the unit of the distance is at 20, the range at 36 (as
 * read by dim-link-app, GPL-3.0). The average is the trip computer's, as Kuras LT takes it; only when the car is set to litres. ---- */
static void car(facts *f)
{
  static int looked, told;
  static void *(*one)(void); static void (*begin)(void *); static void *(*info)(void *, void *);
  static void (*make)(void *), (*unmake)(void *); static int (*average)(void *), (*unit)(void *);
  static u32 room[128], about[64];
  if (!looked) {
    HANDLE q = dll_load(L"QtVictoriaIF.dll"), a = dll_load(L"AppSettingLib.dll");
    looked = 1;
    one = dll_function(q, "?GetInstance@QVICIFCarSignal@@SAPAV1@XZ");
    begin = dll_function(q, "?Initialize@QVICIFCarSignal@@QAAXXZ");
    info = dll_function(q, "?GetInfo@QVICIFCarSignal@@QBA?AUQVICIF_CarSignal_Info@@XZ");
    { void *c = one && begin ? one() : 0; if (c) begin(c); }      /* once, as dim-link-app does before it asks */
    make = dll_function(a, "??0APS_UserDataSetting@@QAA@XZ"); unmake = dll_function(a, "??1APS_UserDataSetting@@UAA@XZ");
    average = dll_function(a, "?GetAvgFuelConsumption@APS_UserDataSetting@@QAAHXZ"); unit = dll_function(a, "?GetFuelConsumptionUnit@APS_UserDataSetting@@QAAEXZ");
  }
  f->range = -1; f->average = 0;
  void *car_ = one && info ? one() : 0;
  if (car_) {
    memset(about, 0xFF, sizeof about);
    info(car_, about);
    if (about[5] == 0 && about[9] < 2000) f->range = (int)about[9];
    if (told != (int)about[9] + 1) { told = (int)about[9] + 1; LOG("[facts] range %d, its unit %d", (int)about[9], (int)about[5]); }
  }
  if (make && unmake && average && unit) {
    make(room);
    int v = average(room), u = unit(room) & 0xFF;
    unmake(room);
    if (u == 0 && v >= 15 && v <= 300) f->average = v;
  }
}

/* what the two files told last. One that is being replaced at the moment is as good as unchanged; after the third time in a row it is gone */
static struct { int day, rate, oil, oil_km, oil_day, oil_part, ta, insurance, uses[USES], price, metres, east, north, diesel, at, gone[2]; char name[52]; } told;
static int fresh(int which, const wchar_t *id)         /* 1: there is something new in `text` */
{
  int r = read_of(id);
  if (r == 1) { told.gone[which] = 0; return 1; }
  if (++told.gone[which] < 3) return 0;
  if (which) told.price = told.at = 0; else { told.day = told.oil = told.oil_day = told.oil_part = told.ta = told.insurance = 0; memset(told.uses, 0, sizeof told.uses); }
  return 0;
}

void facts_read(facts *f, int all)                     /* all: the files and the car too, not only the clock */
{
  static facts was;
  clock_ t;
  GetLocalTime(&t);
  if (all) {
    int gone, now;
    facts d; clock_ g;
    memset(&was, 0, sizeof was);
    was.oil_km = NONE;
    was.year = t.year; was.month = t.month; was.day = t.day;
    car(&was);
    if (fresh(0, L"0x000000C8")) {
      told.day = number("day", 0); told.rate = within("rate", 0, 0, 1000000);       /* metres a day */
      told.oil = number("oil", 0) == 1; told.oil_km = within("oilKm", 0, -2000000, 2000000); told.oil_day = within("oilDue", 0, 0, 200000); told.oil_part = within("oilUsed", 0, 0, 1000);
      told.ta = within("ta", 0, 0, 200000); told.insurance = within("ins", 0, 0, 200000);
      for (int i = 0; i < USES; i++) { char k[5] = "use0"; k[3] = (char)('0' + i); told.uses[i] = within(k, 0, 0, 999); }
    }
    gone = draw_today(&was) - told.day;
    if (gone < 0 || gone > 400) gone = 0;
    was.oil_day = told.oil_day; was.oil_part = told.oil_part; was.ta = told.ta; was.insurance = told.insurance;
    if (told.oil) was.oil_km = told.oil_km - gone * told.rate / 1000;      /* driven since, at the usual rate */
    memcpy(was.uses, told.uses, sizeof was.uses);
    was.book = told.oil || told.oil_day || told.ta || told.insurance;
    if (fresh(1, L"0x000000C7")) {
      told.price = within("price", 0, 0, 99999); told.metres = within("m", 0, 0, 2000000); told.east = within("east", 0, -2000000, 2000000); told.north = within("north", 0, -2000000, 2000000);
      told.diesel = number("diesel", 0) == 1; told.at = number("at", 0);
      name_of(told.name, sizeof told.name);
    }
    GetSystemTime(&g);
    d.year = g.year; d.month = g.month; d.day = g.day;
    now = draw_today(&d) * 1440 + g.hour * 60 + g.minute;
    was.price = told.price; was.metres = told.metres; was.east = told.east; was.north = told.north; was.diesel = told.diesel;
    was.minutes = now - told.at / 60;                  /* below zero: the unit's clock is wrong, and how old it is cannot be said */
    if (was.minutes < 0) was.minutes = was.minutes >= -5 ? 0 : -1;
    memcpy(was.name, told.name, sizeof was.name);
  }
  was.year = t.year; was.month = t.month; was.day = t.day; was.weekday = t.weekday; was.hour = t.hour; was.minute = t.minute;
  *f = was;
}
