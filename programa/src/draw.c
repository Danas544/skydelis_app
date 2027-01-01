/* draw.c - the four looks, on a landscape for each of the five tones (tools/make-scenes.py). What must be readable keeps to
 * x 80..560 and y 44..408: the dials and the car's own lines cover the rest. Light is added to the landscape, never laid over it
 * in plates: what shines behind the wheel must look as if it belonged to the display. */
#include "draw.h"
#include "glyphs.h"

typedef unsigned int u32;
enum { DW = 640, DH = 480, LEFT = -1, MIDDLE = 0 };
static const struct { const char *scene; u32 bright, deep, ground; } TONE[TONES] = {
  { "north", 0x8CF0DC, 0x1E6C78, 0x0B1A24 }, { "amber", 0xFFC46A, 0x9A4A1C, 0x1C1409 }, { "forest", 0xC9EBA6, 0x3B7A58, 0x0B1B13 }, { "red", 0xFF7A62, 0x93201F, 0x1F0C0C }, { "night", 0xC4D4F0, 0x4A5C78, 0x05070B } };
#define ALARM 0xFF7466
#define WARN 0xFFCB6B
#define WHITE 0xFFFFFF
#define PALE 0xCBD6DD
static u32 *sheet;

static u32 mix(u32 a, u32 b, int k)                    /* k of 256 of b */
{
  u32 rb = ((a & 0xFF00FF) * (u32)(256 - k) + (b & 0xFF00FF) * (u32)k) >> 8 & 0xFF00FF, g = ((a & 0xFF00) * (u32)(256 - k) + (b & 0xFF00) * (u32)k) >> 8 & 0xFF00;
  return rb | g;
}
static void dot(int x, int y, u32 c, int k)
{
  if (k <= 0 || x < 0 || y < 0 || x >= DW || y >= DH) return;
  sheet[y * DW + x] = 0xFF000000u | mix(sheet[y * DW + x], c, k > 256 ? 256 : k);
}

/* ---- numbers and words ---- */
typedef struct { char t[120]; int n; } words;
static void put(words *w, const char *s) { while (*s && w->n < 119) w->t[w->n++] = *s++; w->t[w->n] = 0; }
static void num(words *w, int v, int least)
{
  char b[12]; int i = 0, k = v < 0 ? -v : v;
  do { b[i++] = (char)('0' + k % 10); k /= 10; } while ((k || i < least) && i < 11);
  if (v < 0 && w->n < 119) w->t[w->n++] = '-';
  while (i && w->n < 119) w->t[w->n++] = b[--i];
  w->t[w->n] = 0;
}
static void thousands(words *w, int v)
{
  if (v < 0) { put(w, "-"); v = -v; }
  if (v >= 1000) { num(w, v / 1000, 1); put(w, " "); num(w, v % 1000, 3); } else num(w, v, 1);
}
static void tenths(words *w, int v) { num(w, v / 10, 1); put(w, ","); num(w, v % 10, 1); }

static const glyph *letter(int font, const unsigned char **s)
{
  const unsigned char *p = *s;
  int c = *p++, i;
  if (c >= 0xE0 && p[0] && p[1]) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
  else if (c >= 0xC0 && p[0]) { c = (c & 31) << 6 | (p[0] & 63); p++; }
  *s = p;
  for (i = 0; i < FONT[font].many; i++) if (GLYPH[FONT[font].first + i].code == c) return &GLYPH[FONT[font].first + i];
  return 0;                                            /* one that the font was not drawn with is left out */
}
static int width(int font, const char *s)
{
  const unsigned char *p = (const unsigned char *)s; int w = 0;
  while (*p) { const glyph *g = letter(font, &p); if (g) w += g->advance; }
  return w / 16;
}
static void text2(int x, int y, int font, int where, u32 top, u32 foot, const char *s)      /* y: the line it stands on */
{
  const unsigned char *p = (const unsigned char *)s;
  int at = (where == LEFT ? x : x - width(font, s) / 2) * 16;
  while (*p) {
    const glyph *g = letter(font, &p);
    int i, n;
    if (!g) continue;
    for (i = 0, n = g->w * g->h; i < n; i++) {
      int k = GREY[g->at + (unsigned)i / 2] >> (i % 2 * 4) & 15, row = i / g->w, m;
      if (!k) continue;
      m = g->y < 0 ? (row * 256) / -g->y : 256;
      dot((at + 8) / 16 + g->x + i % g->w, y + g->y + row, top == foot ? top : mix(top, foot, m > 256 ? 256 : m), k * 256 / 15);
    }
    at += g->advance;
  }
}
static void text(int x, int y, int font, int where, u32 c, const char *s) { text2(x, y, font, where, c, c, s); }
static void fitted(int x, int y, int font, int where, u32 c, int most, const char *s)      /* a name that is too long ends with dots */
{
  words w = { { 0 }, 0 };
  put(&w, s);
  while (w.n && width(font, w.t) > most) {
    while (w.n && ((unsigned char)w.t[w.n - 1] & 0xC0) == 0x80) w.n--;
    if (w.n) w.n--;
    while (w.n && (w.t[w.n - 1] == ' ' || w.t[w.n - 1] == '.')) w.n--;
    w.t[w.n] = 0; if (w.n < 116) { int n = w.n; put(&w, "…"); if (width(font, w.t) <= most) break; w.n = n; w.t[n] = 0; }
  }
  text(x, y, font, where, c, w.t);
}

/* ---- light and shapes ---- */
static float root(float v)                             /* without a library: the unit's has no sqrtf that we may lean on */
{
  union { float f; u32 i; } g;
  if (v <= 0) return 0;
  g.f = v; g.i = (g.i >> 1) + 0x1FBD1DF5u;
  g.f = (g.f + v / g.f) / 2; g.f = (g.f + v / g.f) / 2;
  return (g.f + v / g.f) / 2;
}
static float sine(float t)                             /* of a turn, 1 is a whole one */
{
  float x, q;
  t -= (float)(int)t; if (t < 0) t += 1;
  if (t > 0.75f) t -= 1; else if (t > 0.25f) t = 0.5f - t;
  x = t * 6.2831853f; q = x * x;
  return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72))));
}
static float cosine(float t) { return sine(t + 0.25f); }
static float turn(float x, float y)                    /* where a point lies, 0..1 clockwise from the right */
{
  float a = x < 0 ? -x : x, b = y < 0 ? -y : y, m = a > b ? b / a : a > 0 ? a / b : 0, q = m * m, v;
  v = m * (0.99978784f + q * (-0.32580840f + q * (0.15557865f - q * 0.04432655f))) / 6.2831853f;
  if (b >= a) v = 0.25f - v;
  if (x < 0) v = 0.5f - v;
  return y < 0 ? 1 - v : v;
}
static int part(float k) { return k >= 1 ? 256 : k <= 0 ? 0 : (int)(k * 256); }
static void shine(int x, int y, u32 c, int k)          /* light on top of what is there */
{
  u32 o; int r, g, b;
  if (k <= 0 || x < 0 || y < 0 || x >= DW || y >= DH) return;
  o = sheet[y * DW + x];
  r = (int)(o >> 16 & 255) + (int)(c >> 16 & 255) * k / 256; g = (int)(o >> 8 & 255) + (int)(c >> 8 & 255) * k / 256; b = (int)(o & 255) + (int)(c & 255) * k / 256;
  sheet[y * DW + x] = 0xFF000000u | (u32)(r > 255 ? 255 : r) << 16 | (u32)(g > 255 ? 255 : g) << 8 | (u32)(b > 255 ? 255 : b);
}
static void glow(float cx, float cy, float rx, float ry, u32 c, float most)      /* most < 0: a shade */
{
  int x, y;
  for (y = (int)(cy - ry); y <= (int)(cy + ry); y++) for (x = (int)(cx - rx); x <= (int)(cx + rx); x++) {
    float dx = ((float)x - cx) / rx, dy = ((float)y - cy) / ry, k = 1 - root(dx * dx + dy * dy);
    if (k <= 0) continue;
    if (most < 0) dot(x, y, 0, part(-most * k * k * (3 - 2 * k))); else shine(x, y, c, part(most * k * k));
  }
}
static void disc(float cx, float cy, float r, u32 c, float most)
{
  int x, y;
  for (y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; y++) for (x = (int)(cx - r) - 1; x <= (int)(cx + r) + 1; x++) {
    float dx = (float)x - cx, dy = (float)y - cy, k = r + 0.5f - root(dx * dx + dy * dy);
    dot(x, y, c, part((k > 1 ? 1 : k) * most));
  }
}
static void stroke(float x0, float y0, float x1, float y1, float w, u32 c, float most)
{
  float ax = x0 < x1 ? x0 : x1, bx = x0 < x1 ? x1 : x0, ay = y0 < y1 ? y0 : y1, by = y0 < y1 ? y1 : y0, ux = x1 - x0, uy = y1 - y0, l = ux * ux + uy * uy;
  int x, y;
  for (y = (int)(ay - w) - 1; y <= (int)(by + w) + 1; y++) for (x = (int)(ax - w) - 1; x <= (int)(bx + w) + 1; x++) {
    float px = (float)x - x0, py = (float)y - y0, t = l > 0 ? (px * ux + py * uy) / l : 0, k;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    px -= t * ux; py -= t * uy; k = w / 2 + 0.5f - root(px * px + py * py);
    dot(x, y, c, part((k > 1 ? 1 : k) * most));
  }
}
/* part of a circle, from..to in turns clockwise from the right, its colour running from one to the other, with light around it */
static void ring(float cx, float cy, float r, float w, float from, float to, u32 c0, u32 c1, float most, float halo)
{
  float out = r + w / 2 + (halo > 0 ? 20 : 1), e[2][2]; int x, y;
  e[0][0] = cx + r * cosine(from); e[0][1] = cy + r * sine(from); e[1][0] = cx + r * cosine(to); e[1][1] = cy + r * sine(to);
  for (y = (int)(cy - out); y <= (int)(cy + out) + 1; y++) for (x = (int)(cx - out); x <= (int)(cx + out) + 1; x++) {
    float dx = (float)x - cx, dy = (float)y - cy, l = root(dx * dx + dy * dy), d = l > r ? l - r : r - l, a, k, m = 0;
    u32 c;
    if (d > w / 2 + 20) continue;
    a = turn(dx, dy); if (a < from - 0.0001f) a += 1;
    if (a > to && to - from < 0.9999f) {
      float ax = (float)x - e[0][0], ay = (float)y - e[0][1], bx = (float)x - e[1][0], by = (float)y - e[1][1], p = root(ax * ax + ay * ay), q = root(bx * bx + by * by);
      d = p < q ? p : q; m = p < q ? 0 : 1;
    } else m = (a - from) / (to - from);
    c = mix(c0, c1, part(m)); k = w / 2 + 0.5f - d;
    if (halo > 0 && k < 1) { float h = 1 - (d - w / 2) / 20; if (h > 0) shine(x, y, c, part(h * h * h * halo)); }
    dot(x, y, c, part((k > 1 ? 1 : k) * most));
  }
}
static void shape(const float q[][2], int n, u32 top, u32 foot, float most)      /* any outline, sixteen looks at each point */
{
  float x0 = q[0][0], x1 = x0, y0 = q[0][1], y1 = y0; int i, j, x, y, u, v;
  for (i = 1; i < n; i++) { if (q[i][0] < x0) x0 = q[i][0]; if (q[i][0] > x1) x1 = q[i][0]; if (q[i][1] < y0) y0 = q[i][1]; if (q[i][1] > y1) y1 = q[i][1]; }
  for (y = (int)y0 - 1; y <= (int)y1 + 1; y++) for (x = (int)x0 - 1; x <= (int)x1 + 1; x++) {
    int in = 0;
    for (v = 0; v < 4; v++) for (u = 0; u < 4; u++) {
      float px = (float)x + (float)u / 4 - 0.375f, py = (float)y + (float)v / 4 - 0.375f; int odd = 0;
      for (i = 0, j = n - 1; i < n; j = i++) if ((q[i][1] > py) != (q[j][1] > py) && px < (q[j][0] - q[i][0]) * (py - q[i][1]) / (q[j][1] - q[i][1]) + q[i][0]) odd = !odd;
      in += odd;
    }
    if (in) dot(x, y, mix(top, foot, part(((float)y - y0) / (y1 - y0 + 1))), part((float)in / 16 * most));
  }
}

/* ---- days ---- */
static int days(int y, int m, int d) { int a = m <= 2, e, o; y -= a; e = y / 400; o = y - e * 400; return e * 146097 + o * 365 + o / 4 - o / 100 + (153 * (m + (a ? 9 : -3)) + 2) / 5 + d - 1 - 719468; }
int draw_today(const facts *f) { return days(f->year, f->month, f->day); }
static void date(words *w, int z)                      /* 2027-05-14 */
{
  int e, o, y, n, m, d;
  z += 719468; e = z / 146097; o = z - e * 146097; y = (o - o / 1460 + o / 36524 - o / 146096) / 365; n = o - (365 * y + y / 4 - y / 100); m = (5 * n + 2) / 153; d = n - (153 * m + 2) / 5 + 1; m += m < 10 ? 3 : -9; y += e * 400 + (m <= 2);
  num(w, y, 4); put(w, "-"); num(w, m, 2); put(w, "-"); num(w, d, 2);
}

/* when the sun rises and sets at 55.3 N, 23.9 E, after Spencer's series */
void draw_sun(const facts *f, int *up, int *down)
{
  int last, m, t, zone = 120; float g = (float)(days(f->year, f->month, f->day) - days(f->year, 1, 1)) / 365, d, sd, cd, noon;
  for (m = 3; m <= 10; m += 7) {                       /* summer time: from the last Sunday of March to the one of October */
    last = days(f->year, m, 31); last -= (last + 4) % 7;
    if (m == 3 ? draw_today(f) < last : draw_today(f) >= last) break;
    if (m == 10) zone = 180;
  }
  d = (0.006918f - 0.399912f * cosine(g) + 0.070257f * sine(g) - 0.006758f * cosine(2 * g) + 0.000907f * sine(2 * g) - 0.002697f * cosine(3 * g) + 0.00148f * sine(3 * g)) / 6.2831853f;
  sd = sine(d); cd = cosine(d);
  noon = 720 - 4 * 23.9f - 229.18f * (0.000075f + 0.001868f * cosine(g) - 0.032077f * sine(g) - 0.014615f * cosine(2 * g) - 0.040849f * sine(2 * g)) + (float)zone;
  for (t = 0; t < 720; t++) if (0.82214f * sd + 0.56928f * cd * cosine((float)t / 1440) < -0.01454f) break;
  *up = (int)(noon - (float)t + 0.5f); *down = (int)(noon + (float)t + 0.5f);
}
static void hours(words *w, int m) { num(w, m / 60 % 24, 1); put(w, ":"); num(w, m % 60, 2); }

/* ---- the looks ---- */
static void nothing(const char *what, const char *then)
{
  glow(320, 196, 260, 90, 0, -0.55f);
  text(320, 194, HEAD, MIDDLE, WHITE, what); text(320, 232, SMALL, MIDDLE, PALE, then);
}

static void clock_(const facts *f, int t)
{
  static const char *const DAY[7] = { "sekmadienis", "pirmadienis", "antradienis", "trečiadienis", "ketvirtadienis", "penktadienis", "šeštadienis" };
  static const char *const MONTH[12] = { "sausio", "vasario", "kovo", "balandžio", "gegužės", "birželio", "liepos", "rugpjūčio", "rugsėjo", "spalio", "lapkričio", "gruodžio" };
  enum { X0 = 130, WIDE = 380, LINE = 276 };
  words w = { { 0 }, 0 }, d = { { 0 }, 0 }, r = { { 0 }, 0 }, o = { { 0 }, 0 }, a = { { 0 }, 0 }, b = { { 0 }, 0 };
  int up, down, x, now = f->hour * 60 + f->minute, late = f->book && f->oil_km != NONE && f->oil_km <= 0; float sun = 0, old = 0;
  glow(320, 122, 250, 96, 0, -0.34f);
  num(&w, f->hour, 1); put(&w, ":"); num(&w, f->minute, 2); text2(320, 168, CLOCK, MIDDLE, WHITE, mix(WHITE, TONE[t].bright, 130), w.t);
  put(&d, DAY[(unsigned)f->weekday % 7]); put(&d, ", "); put(&d, MONTH[(unsigned)(f->month - 1) % 12]); put(&d, " "); num(&d, f->day, 1); put(&d, " d.");
  text(320, 203, TEXT, MIDDLE, WHITE, d.t);
  /* the day as the sun goes: above the line between its rise and its set, and where it is now */
  draw_sun(f, &up, &down);
  glow(320, LINE + 12, 250, 46, 0, -0.4f);
  for (x = 0; x < WIDE; x++) { float k = x < 50 ? (float)x / 50 : x > WIDE - 50 ? (float)(WIDE - x) / 50 : 1; dot(X0 + x, LINE, PALE, part(k * 0.4f)); }
  for (x = -1; x <= WIDE; x++) {
    int m = x * 1440 / WIDE, day = m >= up && m <= down, n = 1440 - down + up, y; float h, s, l, k, edge;
    h = day ? -44 * sine((float)(m - up) / (float)(down - up) / 2) : 17 * sine((float)(m > down ? m - down : m + 1440 - down) / (float)n / 2);
    if (x == now * WIDE / 1440) sun = h;
    s = h - old; old = h; if (x < 0) continue;
    l = root(1 + s * s); edge = x < 24 ? (float)x / 24 : x > WIDE - 24 ? (float)(WIDE - x) / 24 : 1;
    for (y = LINE - 60; y < LINE + 30; y++) {
      float v = (float)(y - LINE) - h; v = (v < 0 ? -v : v) / l; k = (day ? 1.9f : 1.1f) - v;
      if (day && v > 1 && v < 11) shine(X0 + x, y, TONE[t].bright, part((1 - v / 11) * (1 - v / 11) * 0.30f));
      if (day && (float)(y - LINE) > h && y < LINE) shine(X0 + x, y, TONE[t].bright, part(0.20f * ((float)(LINE - y) / 44)));
      if (k > 0) dot(X0 + x, y, day ? mix(TONE[t].bright, WHITE, 70) : PALE, part((k > 1 ? 1 : k) * (day ? 1 : 0.55f) * edge));
    }
  }
  { float sx = X0 + (float)now * WIDE / 1440, sy = LINE + sun; int day = now >= up && now <= down;
    if (day) { glow(sx, sy, 34, 34, TONE[t].bright, 0.9f); disc(sx, sy, 8, WHITE, 1); } else { disc(sx, sy, 8, mix(0, TONE[t].ground, 200), 1); ring(sx, sy, 7, 2.5f, 0, 1, WHITE, WHITE, 1, 0); } }
  hours(&a, up); hours(&b, down);
  text(X0 + up * WIDE / 1440 - 38, LINE - 10, SMALL, MIDDLE, WHITE, a.t); text(X0 + down * WIDE / 1440 + 38, LINE - 10, SMALL, MIDDLE, WHITE, b.t);
  if (f->range >= 0) { thousands(&r, f->range); put(&r, " km"); } else put(&r, "–");
  if (f->book && f->oil_km != NONE) { thousands(&o, f->oil_km < 0 ? 0 : f->oil_km); put(&o, " km"); } else put(&o, "–");
  text(214, 356, HEAD, MIDDLE, WHITE, r.t); text(214, 384, SMALL, MIDDLE, PALE, "galima nuvažiuoti");
  text(426, 356, HEAD, MIDDLE, late ? ALARM : WHITE, o.t); text(426, 384, SMALL, MIDDLE, PALE, "iki tepalų");
}

static void use(const facts *f, int t)
{
  enum { FOOT = 346, HIGH = 104 };
  words w = { { 0 }, 0 }, m = { { 0 }, 0 };
  int i, x, y, n = 0, most = 60, sum = 0, step, wide;
  for (i = 0; i < USES && f->uses[i] > 0; i++) { n++; sum += f->uses[i]; if (f->uses[i] > most) most = f->uses[i]; }
  glow(320, 130, 240, 90, 0, -0.38f);
  if (f->average > 0) tenths(&w, f->average); else put(&w, "–");
  i = width(HUGE, w.t); text2(320 - 46, 154, HUGE, MIDDLE, WHITE, mix(WHITE, TONE[t].bright, 130), w.t);
  text(320 - 46 + i / 2 + 12, 126, TEXT, LEFT, WHITE, "l/100 km"); text(320 - 46 + i / 2 + 12, 153, SMALL, LEFT, PALE, "vidurkis");
  if (!n) { text(320, 272, TEXT, MIDDLE, WHITE, "Tikrų sąnaudų dar nėra"); text(320, 304, SMALL, MIDDLE, PALE, "Dukart įrašyk „Įpyliau čia“"); return; }
  glow(320, 292, 290, 135, 0, -0.72f);
  step = 384 / (n < 6 ? 6 : n); wide = step - 12;
  for (i = 0; i < n; i++) {                            /* the oldest on the left, each a pane of light that stands on the ground and is mirrored in it */
    int h = f->uses[i] * HIGH / most, x0 = 320 + n * step / 2 - (i + 1) * step + 6; u32 c = i ? mix(TONE[t].deep, TONE[t].bright, 110) : TONE[t].bright;
    words v = { { 0 }, 0 };
    if (!i) glow((float)x0 + (float)wide / 2, FOOT - (float)h / 2, (float)wide * 1.25f, (float)h * 0.85f, c, 0.42f);
    for (y = 0; y < h; y++) for (x = 0; x < wide; x++) { float k = 1 - (float)y / (float)h, side = x < 2 || x >= wide - 2 ? 1.25f : 1; dot(x0 + x, FOOT - h + y, c, part((0.30f + 0.62f * k) * side * (i ? 0.8f : 1))); }
    for (x = 0; x < wide; x++) for (y = 0; y < 3; y++) dot(x0 + x, FOOT - h + y, mix(c, WHITE, i ? 70 : 170), 256);
    for (y = 0; y < 26; y++) for (x = 0; x < wide; x++) shine(x0 + x, FOOT + 3 + y, c, part(0.26f * (1 - (float)y / 26) * (1 - (float)y / 26)));
    tenths(&v, f->uses[i]); text(x0 + wide / 2, FOOT - h - 9, i ? SMALL : TEXT, MIDDLE, i ? PALE : WHITE, v.t);
  }
  for (x = 0; x < 420; x++) { float k = x < 80 ? (float)x / 80 : x > 340 ? (float)(420 - x) / 80 : 1; dot(110 + x, FOOT, WHITE, part(k * 0.7f)); }
  put(&m, "tikros sąnaudos, vidutiniškai "); tenths(&m, (sum + n / 2) / n); text(320, 394, SMALL, MIDDLE, WHITE, m.t);
}

/* a point of the compass that lies on the ground before us: right and ahead are in parts of its size */
static void lying(float right, float ahead, float *p) { float k = 1 / (1 + 0.24f * ahead); p[0] = 320 + 172 * right * k; p[1] = 322 - 58 * ahead * k; }
static void fuel(const facts *f, int t)
{
  static const float ARROW[7][2] = { { 0, 0.80f }, { 0.30f, 0.20f }, { 0.12f, 0.24f }, { 0.12f, -0.50f }, { -0.12f, -0.50f }, { -0.12f, 0.24f }, { -0.30f, 0.20f } };
  static const char *const SIDE[4] = { "Š", "R", "P", "V" };
  words w = { { 0 }, 0 }, l = { { 0 }, 0 }, d = { { 0 }, 0 };
  float len, s, c, q[7][2], low[7][2], a[2], b[2]; int i, whole, last;
  if (f->price <= 0) { nothing("Kainų dar nėra", "Atidaryk programą „Kuras LT“"); return; }
  glow(320, 130, 250, 100, 0, -0.42f);
  fitted(320, 84, TEXT, MIDDLE, WHITE, 400, f->name);
  num(&w, f->price / 1000, 1); put(&w, ","); num(&w, f->price % 1000 / 10, 2); num(&l, f->price % 10, 1);      /* as on the board of a filling station */
  whole = width(HUGE, w.t); last = width(LARGE, l.t); i = 320 - (whole + last + 8) / 2;
  text2(i, 186, HUGE, LEFT, WHITE, mix(WHITE, TONE[t].bright, 130), w.t); text2(i + whole + 6, 146, LARGE, LEFT, WHITE, mix(WHITE, TONE[t].bright, 90), l.t);
  text(i + whole + 8, 185, SMALL, LEFT, PALE, "€/l");
  if (f->metres < 1000) { num(&d, f->metres / 10 * 10, 1); put(&d, " m"); } else { tenths(&d, (f->metres + 50) / 100); put(&d, " km"); }
  put(&d, f->diesel ? ", dyzelinas" : ", benzinas");
  if (f->minutes >= 0) put(&d, ", ");
  if (f->minutes < 0) ; else if (f->minutes < 2) put(&d, "ką tik"); else { put(&d, "prieš "); if (f->minutes < 120) { num(&d, f->minutes, 1); put(&d, " min."); } else if (f->minutes < 48 * 60) { num(&d, f->minutes / 60, 1); put(&d, " val."); } else { num(&d, f->minutes / 1440, 1); put(&d, " d."); } }
  text(320, 222, SMALL, MIDDLE, WHITE, d.t);
  glow(320, 322, 240, 104, 0, -0.62f); glow(320, 322, 190, 70, TONE[t].bright, 0.16f);
  for (i = 0; i < 180; i++) {                          /* two rims, and a mark for every ten degrees */
    float u = (float)i / 180, v = (float)(i + 1) / 180, k = 0.62f - 0.3f * cosine(u);
    lying(sine(u), cosine(u), a); lying(sine(v), cosine(v), b); stroke(a[0], a[1], b[0], b[1], 2.4f, mix(TONE[t].bright, WHITE, 60), k);
    lying(sine(u) * 0.62f, cosine(u) * 0.62f, a); lying(sine(v) * 0.62f, cosine(v) * 0.62f, b); stroke(a[0], a[1], b[0], b[1], 1.0f, TONE[t].bright, k * 0.5f);
    if (i % 5 == 0 && i % 45) { lying(sine(u) * 0.97f, cosine(u) * 0.97f, a); lying(sine(u) * (i % 15 ? 0.91f : 0.85f), cosine(u) * (i % 15 ? 0.91f : 0.85f), b); stroke(a[0], a[1], b[0], b[1], 1.6f, WHITE, k); }
  }
  for (i = 0; i < 4; i++) { lying(sine((float)i / 4) * 0.84f, cosine((float)i / 4) * 0.84f, a); text((int)a[0], (int)a[1] + 8, SMALL, MIDDLE, i ? PALE : WHITE, SIDE[i]); }
  len = root((float)f->east * (float)f->east + (float)f->north * (float)f->north); s = len > 0 ? (float)f->east / len : 0; c = len > 0 ? (float)f->north / len : 1;
  for (i = 0; i < 7; i++) { float x = ARROW[i][0], y = ARROW[i][1] * 0.86f; lying(x * c + y * s, y * c - x * s, q[i]); low[i][0] = q[i][0]; low[i][1] = q[i][1]; }
  glow(320, 326, 120, 44, TONE[t].bright, 0.5f);
  for (i = 9; i > 0; i--) { int j; for (j = 0; j < 7; j++) low[j][1] = q[j][1] - 10 + (float)i; shape((const float (*)[2])low, 7, mix(TONE[t].deep, TONE[t].bright, 60), TONE[t].deep, 1); }
  for (i = 0; i < 7; i++) q[i][1] -= 10;
  shape((const float (*)[2])q, 7, WHITE, TONE[t].bright, 1);
}

static void until(int x, int day, int today, const char *what)
{
  words w = { { 0 }, 0 };
  if (day > 0) date(&w, day); else put(&w, "–");
  text(x, 364, TEXT, MIDDLE, day > 0 && day < today ? ALARM : day > 0 && day - today < 30 ? WARN : WHITE, w.t); text(x, 391, SMALL, MIDDLE, PALE, what);
}
static void care(const facts *f, int t)
{
  const float FROM = 0.375f, TO = 1.125f, CX = 320, CY = 190;
  words w = { { 0 }, 0 };
  int left = f->oil_km != NONE ? f->oil_km : f->oil_day > 0 ? f->oil_day - draw_today(f) : NONE, days_ = f->oil_km == NONE && left != NONE;
  int used = f->oil_part < 0 ? 0 : f->oil_part > 1000 ? 1000 : f->oil_part, late = left != NONE && (days_ ? left < 0 : left <= 0), old = f->oil_day > 0 && f->oil_day < draw_today(f), i;
  float end = TO - (TO - FROM) * (float)used / 1000; u32 c = late || old ? ALARM : used > 900 ? WARN : TONE[t].bright;
  if (!f->book) { nothing("Knygelė dar tuščia", "Atidaryk programą „Knygelė“"); return; }
  glow(CX, CY, 215, 190, 0, -0.6f); disc(CX, CY, 134, mix(0, TONE[t].ground, 130), 0.62f);
  ring(CX, CY, 136, 3, 0.5f, 1.0f, PALE, WHITE, 0.55f, 0); ring(CX, CY, 136, 3, 0, 0.5f, mix(PALE, 0, 110), mix(PALE, 0, 170), 0.55f, 0);      /* the rim, lit from above */
  for (i = 0; i <= 60; i++) {
    float a = FROM + (TO - FROM) * (float)i / 60, k = cosine(a), s = sine(a), in = i % 20 == 0 ? 112 : i % 4 == 0 ? 117 : 122; int on = a <= end + 0.001f && !late && !old;
    stroke(CX + k * in, CY + s * in, CX + k * 128, CY + s * 128, i % 20 == 0 ? 3.2f : i % 4 == 0 ? 2.2f : 1.2f, late || old ? ALARM : on ? WHITE : PALE, on ? 0.95f : 0.4f);
  }
  ring(CX, CY, 101, 9, FROM, TO, mix(c, 0, 190), mix(c, 0, 190), 0.9f, 0);
  if (!late && !old && used < 995) { ring(CX, CY, 101, 9, FROM, end, mix(TONE[t].deep, c, 90), mix(c, WHITE, 60), 1, 0.75f); disc(CX + 101 * cosine(end), CY + 101 * sine(end), 8, WHITE, 1); }
  text(320, 158, SMALL, MIDDLE, PALE, "Tepalai");
  if (left == NONE) put(&w, "–"); else thousands(&w, late ? -left : left);
  text2(320, 212, LARGE, MIDDLE, late ? ALARM : WHITE, late ? ALARM : mix(WHITE, c, 110), w.t); text(320, 242, SMALL, MIDDLE, PALE, days_ ? (late ? "d. per vėlai" : "d. liko") : late ? "km viršyta" : "km liko");
  if (f->oil_day > 0) { words d = { { 0 }, 0 }; put(&d, "iki "); date(&d, f->oil_day); text(320, 288, SMALL, MIDDLE, old ? ALARM : WHITE, d.t); }
  until(200, f->ta, draw_today(f), "techninė apžiūra"); until(440, f->insurance, draw_today(f), "draudimas");
}

const char *draw_scene(int tone) { return TONE[tone < 0 || tone >= TONES ? 0 : tone].scene; }
void draw_picture(unsigned *to, int look, int tone, const facts *f, const unsigned *scene)
{
  int x, y;
  sheet = to;
  if (tone < 0 || tone >= TONES) tone = 0;
  for (y = 0; y < DH; y++) {
    int k = y < 144 ? y * 256 / 144 : y > 384 ? (479 - y) * 256 / 96 : 256;
    u32 c = 0xFF000000u | mix(0, TONE[tone].ground, k);
    for (x = 0; x < DW; x++) to[y * DW + x] = scene ? scene[y * DW + x] | 0xFF000000u : c;
  }
  if (look == 1) clock_(f, tone); else if (look == 2) use(f, tone); else if (look == 3) fuel(f, tone); else care(f, tone);
}
