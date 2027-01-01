/* show.c - shows the look that is chosen on the screen until it is taken off, or the car drives
 *
 * Two threads. The one that owns the driver display only copies, shows and puts back: it never waits for a file, the car's libraries or a
 * drawing, so that the car's own map is back at once whatever the other one is doing. */
#include "sample.h"
#include "draw.h"

volatile int show_now, show_drives, show_tone, show_busy;
static volatile int asked, heard;                      /* heard: the car tells whether it drives. Without that nothing is shown */

void show_ask(int what) { if (what == asked || show_drives) what = 0; if (what) display_note = 0; asked = what; }      /* tapped again: off */
int show_allowed(void) { return asked && heard && !show_drives; }

/* ---- whether the car drives, from two sides: the unit restricts the driver's use of the screen, or the car's speed is not that of standing.
 * The first speaks only when it changes, the second all the time. Either of them is enough to take the picture off ---- */
static volatile int restricted, moves;
static void drives(void) { int d = restricted || moves; show_drives = d; if (d) asked = 0; }
static void other(void *self, int a, int b) { (void)self; (void)a; (void)b; }
static void hu_speed(void *self, int level, int limited) { (void)self; (void)level; restricted = (limited & 0xFF) != 0; drives(); }
static void stat_speed(void *self, int x, int y, u32 both) { u32 v = both >> 16; (void)self; (void)x; (void)y; if (v < 400) { moves = v >= 3; drives(); } }      /* km/h above, heading below */
#define FOUR (void *)other, (void *)other, (void *)other, (void *)other
static void *const hu_calls[20] = { (void *)other, (void *)other, (void *)hu_speed, (void *)other, FOUR, FOUR, FOUR, FOUR };
static void *const stat_calls[20] = { (void *)other, (void *)other, (void *)other, (void *)stat_speed, (void *)other, (void *)other, (void *)other, (void *)stat_speed, FOUR, FOUR, FOUR };
static const void *const hu_listener[1] = { hu_calls }, *const stat_listener[1] = { stat_calls };
static void listen_to_car(void)
{
  HANDLE q = dll_load(L"QtVictoriaIF.dll");
  void *(*info)(void) = dll_function(q, "?GetInstance@QVICIFHUInfo@@SAPAV1@XZ");
  unsigned char (*listen)(void *, const void *) = dll_function(q, "?AddEventCallback@QVICIFHUInfo@@QAA_NPBVAbstractQVICIFHUInfoCallBack@@@Z");
  /* the speed: as dim-link-app by Roope Kuisma takes it (GPL-3.0), seen to work in a car with an IHU 3.2 */
  void *(*stat)(void) = dll_function(q, "?GetInstance@QVICIFCarStat@@SAPAV1@XZ");
  void (*begin)(void *) = dll_function(q, "?Initialize@QVICIFCarStat@@QAAXXZ");
  unsigned char (*follow)(void *, const void *) = dll_function(q, "?AddEventCallback@QVICIFCarStat@@QAA_NPBVAbstractQVICIFCarStatCallBack@@@Z");
  void (*tell)(void *, int) = dll_function(q, "?RequestNotificationSetCarStat@QVICIFCarStat@@QBAXW4QVICIF_NOTIFICATION_SET@1@@Z");
  void *hu = info ? info() : 0, *st = stat && begin && follow && tell ? stat() : 0;
  int a = hu && listen ? listen(hu, hu_listener) & 0xFF : 0, b = 0;
  if (st) { begin(st); b = follow(st, stat_listener) & 0xFF; if (b) tell(st, 1); }
  LOG("[car] heard: the restriction while driving %d, the speed %d", a, b);
  heard = a || b;
}

/* ---- the colours are remembered ---- */
static void tone_file(wchar_t *path) { wsprintfW(path, L"%stone.txt", g_data); }
static void tone_load(void)
{
  wchar_t path[320]; char c = 0; DWORD got = 0;
  tone_file(path);
  HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) return;
  if (ReadFile(h, &c, 1, &got, 0) && got == 1 && c >= '0' && c < '0' + TONES) show_tone = c - '0';
  CloseHandle(h);
}
void show_colours(int tone) { if (tone >= 0 && tone < TONES) show_tone = tone; }

/* the landscape of a tone; 0 if it cannot be read: then there is a plain ground */
static const u32 *scene(int tone)
{
  static u32 sheet[W * H]; static int have = -1, good;
  if (have != tone) {
    wchar_t path[340], name[16]; const char *s = draw_scene(tone); int i = 0;
    for (; s[i] && i < 15; i++) name[i] = (wchar_t)s[i];
    name[i] = 0;
    wsprintfW(path, L"%s%s.png", g_scenes, name);
    good = picture_load(path, sheet, W, H); have = tone;
  }
  return good ? sheet : 0;
}

/* ---- the picture is made here: files, the car's numbers, the drawing ---- */
static u32 work[W * H];
static volatile int made, made_for;                    /* 1: `work` holds a picture, until the other thread has taken it */
static volatile int lost;                              /* counts up when what was made is no longer on show */

static DWORD work_thread(void *unused)
{
  static facts f, on;
  int kept, drawn = 0, tone = -1, seen = -1;
  u32 since = 0, n = 0;
  (void)unused;
  tone_load(); kept = show_tone;
  for (;; Sleep(50)) {
    int what = asked, t = show_tone;
    if (!what) {
      drawn = 0;
      if (t != kept && !show_busy) { wchar_t path[320]; char c = (char)('0' + (kept = t)); tone_file(path); keep(path, &c, 1); }
      continue;
    }
    if (made || !heard) continue;
    u32 now = GetTickCount();
    if (!drawn || now - since >= 20000) { since = now; facts_read(&f, 1); } else if (n++ % 20 == 0) facts_read(&f, 0);
    if (drawn == what && tone == t && seen == lost && !memcmp(&f, &on, sizeof f)) continue;
    seen = lost; on = f; drawn = what; tone = t;
    draw_picture(work, what, t, &on, scene(t));
    made_for = what;
    __sync_synchronize();
    made = 1;
  }
}

/* ---- and shown here ---- */
static DWORD show_thread(void *unused)
{
  int have = 0, what = 0;
  (void)unused;
  Sleep(500);
  display_repair();
  listen_to_car();
  for (;; Sleep(what ? 20 : 50)) {
    if (show_drives) asked = 0;                        /* a tap that came at the same moment does not wait for the next stop */
    what = asked;
    if (what && !heard) { display_note = L"The car does not tell whether it stands."; asked = what = 0; }
    if (!what) {
      if (show_busy) { display_close(); show_busy = 0; show_now = 0; }
      if (have || made) { have = made = 0; lost++; }   /* what was made meanwhile is old by the next time */
      continue;
    }
    if (made) {
      if (made_for == what) { for (int i = 0; i < W * H; i++) display_sheet[i] = work[i]; display_changed(0, H); have = what; } else lost++;
      __sync_synchronize();
      made = 0;
    }
    if (have != what) continue;                        /* the one before stays until this one is made */
    if (show_now != what) LOG("[show] look %d", what);
    show_busy = 1;
    if (display_put()) show_now = what;
    else __sync_val_compare_and_swap(&asked, what, 0);      /* it did not work, or may not be: all is put back above */
  }
}

void show_start(void)
{
  DWORD id;
  for (int i = 0; i < 2; i++) {
    HANDLE h = CreateThread(0, 0x40000, i ? work_thread : show_thread, 0, 0x10000 /* STACK_SIZE_PARAM_IS_A_RESERVATION */, &id);
    if (h) CloseHandle(h); else LOG("[show] a thread cannot be started, error %u", GetLastError());
  }
}

void show_end(void)                                    /* before the program ends: the car's map first */
{
  asked = 0; heard = 0;
  for (int i = 0; i < 75 && show_busy; i++) Sleep(20);
}
