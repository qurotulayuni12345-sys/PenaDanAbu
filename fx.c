/* Sprite, animasi, layar judul, dan audio. Semua karya orisinal, dibuat lewat kode. */
#include <pspaudiolib.h>
#include <string.h>
#include "game.h"
#include "fx.h"

/* ---------- sprite 12x14 ---------- */
static const char *HEAD[7][5] = {
 {"....hhhh....","...hhhhhh...","...hsssshh..","...skssks...","....ssss...."},  /* Pencatat */
 {"....hhhh....","..hhhhhhhh..","..hhsssshh..","..hhkssk hh.","...hssssh..."},  /* Peracik */
 {"....wwww....","...wwwwww...","...wwwwwww..","...wkwwkw...","....ssss...."},  /* Penjaga */
 {".........w..","....hhhhw...","..hhhhhhhh..","...skssks...","....ssss...."},  /* Pemanah */
 {".....hh.....","....hhhh....",".hhhhhhhhhh.","...skssks...","....ssss...."},  /* Penyihir */
 {"............","...kkkkkk...","..kkkkkkkk..","...skssks...","....ssss...."},  /* Penagih */
 {"....hhhh....","...hhhhhh...","..hhkkkkhh..","..hhkwkwhh..","...hkkkkh..."}}; /* Tangan Kelabu */
static const char *BODY[9] = {
 "...ccccccw..","..ccccccccw.",".sccdccdccw.",".s.cccccc.s.","...dddddd.w.",
 "...cccccc...","...cc..cc...","...dd..dd...","..kkk..kkk.."};
static void sprite(int x, int y, int type, unsigned cloth, unsigned hat, int flip, int step) {
  for (int r = 0; r < 14; r++) {
    const char *s = r < 5 ? HEAD[type][r] : BODY[r-5];
    for (int i = 0; i < 12; i++) {
      char p = s[flip ? 11-i : i];
      if (p == '.' || p == ' ') continue;
      if (step && r >= 12 && (i < 6) == (step == 1)) continue;   /* kaki terangkat */
      unsigned c = p == 's' ? 0xFF90C0F0 : p == 'w' ? 0xFFE0E0E0 : p == 'h' ? hat :
                   p == 'c' ? cloth : p == 'd' ? ((cloth >> 1) & 0x7F7F7F) | 0xFF000000 : 0xFF101010;
      rect(x + i*2, y + r*2, 2, 2, c);
    }
  }
}

/* ---------- animasi ---------- */
static Unit old[NU];
static int timer, moving, hitter = -1, delta[NU], mark[NU], ox[NU], oy[NU], frame;
static int sx_of(int x, int y) { return 170 + (x-y)*20; }
static int sy_of(int x, int y) { int h = height(x, y); return 62 + (x+y)*10 - (h < 0 ? 0 : h)*10; }
void fx_sync(void) { memcpy(old, U, sizeof old); timer = moving = 0; }
void fx_diff(int actor) {
  int moved = 0, hit = 0, heal = 0, magic = 0;
  int m[NU] = {0}, d[NU] = {0};
  for (int i = 0; i < NU; i++) {
    if (old[i].hp > 0 && (old[i].x != U[i].x || old[i].y != U[i].y)) {
      ox[i] = sx_of(old[i].x, old[i].y) - sx_of(U[i].x, U[i].y);
      oy[i] = sy_of(old[i].x, old[i].y) - sy_of(U[i].x, U[i].y);
      m[i] = moved = 1;
    }
    d[i] = U[i].hp - old[i].hp;
    if (d[i] < 0) hit = 1;
    if (d[i] > 0) heal = 1;
    if (U[i].casting && !old[i].casting) magic = 1;
    for (int e = 0; e < 3; e++) if (U[i].dur[e] > old[i].dur[e]) { magic = 1; if (!d[i]) m[i] |= 2; }
  }
  memcpy(old, U, sizeof old);
  if (!moved && !hit && !heal && !magic) return;
  memcpy(mark, m, sizeof m); memcpy(delta, d, sizeof d);
  moving = moved ? 16 : 0; timer = moving + (hit || heal || magic ? 36 : 0);
  hitter = hit ? actor : -1;
  if (!moving) sfx(hit ? SFX_HIT : heal ? SFX_HEAL : SFX_MAGIC);
}
int fx_busy(void) { return timer > 0; }
void fx_step(void) {
  frame++;
  if (!timer) return;
  timer--;
  if (moving && !--moving && timer) {   /* selesai berjalan, lanjut efek */
    for (int i = 0; i < NU; i++) if (delta[i] < 0) { sfx(SFX_HIT); return; }
    sfx(SFX_MAGIC);
  }
}
static void number(int x, int y, int n, unsigned c) {
  static const char *D[10] = {"757","262","717","737","571","747","757","711","775","757"};
  static const unsigned char G[10][5] = {{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,3,1,7},{5,5,7,1,1},
                                         {7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7}};
  (void)D;
  int len = n > 99 ? 3 : n > 9 ? 2 : 1;
  for (int k = len-1; k >= 0; k--, n /= 10)
    for (int r = 0; r < 5; r++) for (int i = 0; i < 3; i++)
      if (G[n%10][r] & (4 >> i)) rect(x + k*8 + i*2, y + r*2, 2, 2, c);
}
void draw_units(int cur) {
  static const unsigned HAT[7] = {0xFF305080,0xFF40A060,0xFFB0B0B0,0xFF308040,0xFFA04080,0xFF202020,0xFF707070};
  static const unsigned CLOTH[7] = {0xFFD07030,0xFF60B070,0xFFA08060,0xFF409060,0xFFC05090,0xFF3040B0,0xFF808080};
  for (int s = 0; s <= 2*(N-1); s++) for (int i = 0; i < NU; i++) {
    Unit *u = &U[i];
    if (u->x + u->y != s || (u->hp <= 0 && !(timer && delta[i] < 0))) continue;
    if (!u->maxhp || (u->hp <= 0 && (timer/3 & 1))) continue;
    int x = sx_of(u->x, u->y), y = sy_of(u->x, u->y), step = 0;
    if (moving && (mark[i] & 1)) {
      x += ox[i]*moving/16; y += oy[i]*moving/16 - (moving/4 & 1)*2; step = 1 + (moving/4 & 1);
    }
    if (!moving && timer > 24 && i == hitter) x += (u->dir == EAST || u->dir == NORTH) ? 6 : -6;  /* maju */
    if (!moving && timer && delta[i] < 0) x += (timer & 2) ? 2 : -2;                             /* goyah */
    int type = i < NP ? u->job : u->mark == 'T' || u->mark == 'P' ? 6 : 5;
    if (i == cur) rect(x-9, y+4, 18, 3, 0xFF40E0FF);
    sprite(x-12, y-22, type, CLOTH[type], HAT[type], u->dir == WEST || u->dir == SOUTH, step);
    static const int fx[4] = {10,10,-13,-13}, fy[4] = {-16,2,2,-16};
    rect(x+fx[u->dir], y+fy[u->dir], 3, 3, 0xFFFFFFFF);
    rect(x-10, y-27, 20, 3, 0xFF000000);
    if (u->hp > 0) rect(x-10, y-27, 20*u->hp/u->maxhp, 3, i < NP ? 0xFF40E040 : 0xFF4040E0);
    if (!timer || moving) continue;
    int t = 36 - timer;
    if (delta[i]) number(x-6, y-38 - t/3, delta[i] < 0 ? -delta[i] : delta[i], delta[i] < 0 ? 0xFF40E0FF : 0xFF60FF60);
    if (delta[i] > 0 || (mark[i] & 2))     /* percikan cahaya */
      for (int k = 0; k < 8; k++) rect(x - 14 + (k*11) % 28, y - (k*7 + t*2) % 30, 3, 3, delta[i] > 0 ? 0xFF80FF80 : 0xFFFF80E0);
    if (delta[i] < 0 && t < 12)            /* tebasan */
      for (int k = -t; k <= t; k++) { rect(x+k, y-8+k, 3, 3, 0xFFFFFFFF); rect(x+k, y-8-k, 2, 2, 0xFF80C0FF); }
  }
}

/* ---------- layar judul ---------- */
static void big(int x, int y, const char *s, unsigned c) {
  static const char L[] = "PENADBU";
  static const unsigned char G[7][7] = {{30,17,17,30,16,16,16},{31,16,16,30,16,16,31},{17,25,25,21,19,19,17},
    {14,17,17,31,17,17,17},{30,17,17,17,17,17,30},{30,17,17,30,17,17,30},{17,17,17,17,17,17,14}};
  for (; *s; s++, x += 30) {
    const char *p = strchr(L, *s);
    if (!p) continue;
    for (int r = 0; r < 7; r++) for (int i = 0; i < 5; i++)
      if (G[p-L][r] & (16 >> i)) rect(x + i*5, y + r*5, 5, 5, c);
  }
}
void draw_title(void) {
  for (int y = 0; y < 272; y += 4) rect(0, y, 480, 4, 0xFF000000 | (40 - y/8) << 16 | (y/6));
  for (int i = 0; i < 16; i++) rect(i*31, 225 - (i*37)%50, 26, 60, 0xFF100808);   /* atap kota */
  for (int i = 0; i < 40; i++)                                                  /* abu beterbangan */
    rect((i*97 + frame/3) % 480, 271 - (i*53 + frame) % 272, 2, 2, i % 3 ? 0xFF808080 : 0xFF3080FF);
  big(130, 40, "PENA", 0xFF80E0FF);
  big(145, 90, "DAN", 0xFFB0B0B0);
  big(160, 140, "ABU", 0xFF3070E0);
}

/* ---------- audio: melodi orisinal, disintesis ---------- */
static const short TUNE[2][16] = {
  {220,0,262,330,294,0,262,247, 220,0,175,220,196,0,247,0},
  {147,147,220,147,175,175,262,233, 147,147,220,294,262,220,196,220}};
static volatile int track, fx_id, fx_pos;
void sfx(int id) { fx_id = id; fx_pos = 0; }
void music(int t) { track = t; }
void audio_mix(void *buf, unsigned int n, void *user) {
  static unsigned pos, phase, bass, phase2, noise = 1;
  short *out = buf;
  (void)user;
  for (unsigned i = 0; i < n; i++) {
    int step = track ? 7000 : 13000, k = (pos / step) % 16, v = 0;
    int f = TUNE[track][k];
    phase += f * 97391u;                /* 2^32 / 44100 */
    bass += TUNE[track][k & ~3] / 2 * 97391u;
    if (f) v += ((phase >> 31) ? 900 : -900) * (int)(step - pos % step) / step;
    v += (int)((bass >> 31 ? ~bass : bass) >> 20) - 1024;   /* bass segitiga */
    if (fx_id && fx_pos < 8000) {
      int env = 8000 - fx_pos;
      noise = noise * 1103515245u + 12345;
      int hz = fx_id == SFX_SEL ? 880 : fx_id == SFX_HEAL ? 440 + fx_pos/10 : 300 + ((fx_pos/400) & 1)*300;
      phase2 += hz * 97391u;
      if (fx_id == SFX_HIT) v += ((int)(noise >> 16 & 0x3FFF) - 8192) * env / 8000;
      else if (fx_id != SFX_SEL || fx_pos < 2000) v += ((phase2 >> 31) ? 3000 : -3000) * env / 8000;
      fx_pos++;
    }
    out[2*i] = out[2*i+1] = v;
    pos++;
  }
}
void audio_start(void) { pspAudioInit(); pspAudioSetChannelCallback(0, audio_mix, 0); }
