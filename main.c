#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#include "fx.h"
PSP_MODULE_INFO("PenaDanAbu", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static int exit_cb(int a, int b, void *c) { sceKernelExitGame(); return 0; }
static int cb_thread(SceSize n, void *p) {
  sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_cb, NULL));
  sceKernelSleepThreadCB(); return 0;
}
static u32 off = 0, *fb;
#define WHITE 0xFFFFFFFF
#define YELLOW 0xFF40E0FF
void rect(int x, int y, int w, int h, unsigned c) {
  for (int j = y; j < y+h; j++) for (int i = x; i < x+w; i++)
    if (i >= 0 && i < 480 && j >= 0 && j < 272) fb[j*512 + i] = c;
}
static void text(int col, int row, u32 c, const char *s) {
  pspDebugScreenSetXY(col, row); pspDebugScreenSetTextColor(c); pspDebugScreenPrintf("%s", s);
}
static void begin(void) {
  fb = (u32 *)(0x44000000 + off);
  pspDebugScreenSetOffset(off);
  rect(0, 0, 480, 272, 0xFF000000);
}
static void flip(void) {
  sceDisplayWaitVblankStart();
  sceDisplaySetFrameBuf((void *)(0x44000000 + off), 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
  off ^= 0x88000;
}

static const char *const LOSE[] = {"Julian: Belum... catatanku belum selesai.", NULL};

enum { TITLE, TALK, MENU, MOVE, SKILLS, TARGET, FACE, ENEMY, CAMP, CHAR, SHOP, WORLD };
static int state = TITLE, cur, cx, cy, sel, skill, moved, acted, ox, oy, odir, line, timer, paused;
static const char *const *talk;
static int reach[N][N];
static int who, pick, ware;
static const char *note = "";
#define SAVEFILE "save.dat"

static int after;            /* 1 = mulai bertarung setelah dialog */
static void say(const char *const *t) { after = 0; talk = t; line = 0; state = TALK; }
static void finish(void) {
  if (winner() > 0) {
    gold += REWARD; if (battle >= cleared) cleared = battle + 1;
    note = cleared == NBATTLE ? "Bab 1 tamat! Hadiah 200 koin" : "Menang! Hadiah 200 koin"; say(B[battle].win);
  }
  else { note = "Kalah. Coba lagi"; say(LOSE); }
}
static void start_turn(void) {
  if (winner()) { finish(); return; }
  int n = next_turn();
  if (n < 0) { finish(); return; }
  cur = n;
  cx = U[cur].x; cy = U[cur].y; sel = moved = acted = 0;
  state = U[cur].team ? ENEMY : MENU; timer = 40;
}
static int my_skill(int i) { return U[cur].job*2 + i; }

static void draw_tile(int x, int y) {
  char c = MAP[y][x];
  int h = c == 'T' ? 3 : c == 'P' ? 2 : c - '0';
  int sx = 170 + (x-y)*20, sy = 62 + (x+y)*10 - h*10;
  u32 top = c == 'T' ? 0xFF707070 : c == 'P' ? 0xFF306090 : ((x+y)&1 ? 0xFF507850 : 0xFF5C8A5C);
  if (state == MOVE && reach[y][x] >= 0) top = 0xFFB08040;
  for (int i = 0; i < NU; i++)
    if (U[i].hp > 0 && U[i].casting && abs(U[i].tx - x) + abs(U[i].ty - y) <= S[U[i].cskill].area) top = 0xFFA040A0;
  if (state == TARGET && valid_target(cur, skill, x, y)) top = 0xFF4060C0;
  for (int dx = -20; dx < 20; dx++)
    rect(sx+dx, sy + 10 - abs(dx)/2, 1, h*10 + 6, dx < 0 ? 0xFF283848 : 0xFF384C60);
  for (int dy = -10; dy <= 10; dy++) {
    int w = 20 - 2*abs(dy);
    rect(sx-w, sy+dy, 2*w, 1, top);
  }
  if (x == cx && y == cy) { rect(sx-7, sy-2, 14, 4, YELLOW); }
  if (B[battle].goal == G_REACH && x == B[battle].gx && y == B[battle].gy) rect(sx-5, sy-4, 10, 8, 0xFF00D0FF);
}
static void draw_battle(void) {
  for (int s = 0; s <= 2*(N-1); s++)
    for (int x = 0; x < N; x++) { int y = s - x; if (y >= 0 && y < N) draw_tile(x, y); }
  draw_units(cur);
  int u = unit_at(cx, cy);
  if (u < 0) u = cur;
  pspDebugScreenSetTextColor(WHITE); pspDebugScreenSetXY(2, 1);
  if (B[battle].goal == G_REACH) pspDebugScreenPrintf("Julian ke petak kuning");
  else if (B[battle].goal == G_PROTECT) pspDebugScreenPrintf("Lindungi Mila: %d/%d", jturns, B[battle].turns);
  else pspDebugScreenPrintf("Kalahkan semua musuh");
  text(50, 1, U[u].team ? 0xFF8080FF : 0xFFFFC080, U[u].name);
  pspDebugScreenSetTextColor(WHITE);
  pspDebugScreenSetXY(50, 2); pspDebugScreenPrintf("HP %d/%d", U[u].hp, U[u].maxhp);
  pspDebugScreenSetXY(50, 3); pspDebugScreenPrintf("MP %d  CT %d", U[u].mp, U[u].ct);
  if (u < NP) {
    text(50, 7, WHITE, J[U[u].job].name);
    pspDebugScreenSetXY(50, 8); pspDebugScreenPrintf("Lv %d EXP %d", P[u].level, P[u].exp);
  }
  if (U[u].casting) text(50, 6, YELLOW, "Merapal...");
  if (last_cast >= 0) {
    pspDebugScreenSetTextColor(YELLOW); pspDebugScreenSetXY(2, 29);
    pspDebugScreenPrintf("%s melepas %s!", U[last_caster].name, S[last_cast].name);
  }
  if (U[u].dur[BUFF]) text(50, 4, YELLOW, "PA naik");
  if (U[u].dur[VULN]) text(50, 5, YELLOW, "Tersingkap");
  if (U[u].dur[GUARD]) text(50, 6, YELLOW, "Bertahan");
  if (state == MENU) {
    const char *m[4] = {"Gerak", "Serang", "Skill", "Tunggu"};
    for (int i = 0; i < 4; i++) {
      u32 c = (i == 0 && moved) || ((i == 1 || i == 2) && acted) ? 0xFF606060 : i == sel ? YELLOW : WHITE;
      text(50, 9+i, c, i == sel ? ">" : " "); text(52, 9+i, c, m[i]);
    }
  }
  if (state == SKILLS) for (int i = 0; i < 2; i++) {
    int k = my_skill(i);
    pspDebugScreenSetTextColor(!knows(cur, k) || U[cur].mp < S[k].mp ? 0xFF606060 : i == sel ? YELLOW : WHITE);
    pspDebugScreenSetXY(50, 9+i*2); pspDebugScreenPrintf("%s%s", i == sel ? ">" : " ", S[k].name);
    pspDebugScreenSetXY(52, 10+i*2); pspDebugScreenPrintf(knows(cur, k) ? "MP %d" : "belum dipelajari", S[k].mp);
  }
  if (state == FACE) text(2, 31, YELLOW, "Pilih arah hadap dengan D-pad, lalu X");
  else text(2, 31, WHITE, "X pilih  O batal  SEGITIGA lihat  START jeda");
}
static void row(int col, int y, int on, const char *s) {
  text(col, y, on ? YELLOW : WHITE, on ? ">" : " "); text(col+2, y, on ? YELLOW : WHITE, s);
}
static void draw_camp(void) {
  static const char *nm[NP] = {"Julian", "Mila", "Bram"};
  static const char *slot[3] = {"Senjata", "Baju", "Aksesori"};
  char b[64];
  pspDebugScreenSetTextColor(YELLOW);
  pspDebugScreenSetXY(4, 2); pspDebugScreenPrintf("Koin: %d", gold);
  if (state == CAMP) {
    static const char *menu[4] = {"Toko", "Simpan game", "Muat game", "Peta dunia"};
    for (int i = 0; i < NP; i++) {
      snprintf(b, sizeof b, "%-7s %s Lv %d", nm[i], J[P[i].job].name, P[i].level);
      row(18, 7+i*2, who == i, b);
    }
    for (int i = 0; i < 4; i++) row(18, 14+i*2, who == NP+i, menu[i]);
    text(4, 30, WHITE, note); text(4, 32, WHITE, "X pilih");
  } else if (state == SHOP) {
    for (int i = 1; i < NITEM; i++) {
      const Item *t = &I[i];
      snprintf(b, sizeof b, "%-15s %3d koin  punya %d", t->name, t->price, own[i]);
      row(10, 5+i*2, ware == i, b);
    }
    const Item *t = &I[ware];
    pspDebugScreenSetTextColor(WHITE); pspDebugScreenSetXY(4, 27);
    pspDebugScreenPrintf("%s: HP+%d MP+%d PA+%d MA+%d WP+%d Spd+%d Move+%d",
      slot[t->slot], t->hp, t->mp, t->pa, t->ma, t->wp, t->speed, t->move);
    text(4, 32, WHITE, "X beli  O kembali");
  } else {
    Unit u = make_hero(who);
    pspDebugScreenSetTextColor(WHITE);
    pspDebugScreenSetXY(4, 5); pspDebugScreenPrintf("%s Lv %d  Job < %s >  JP %d", nm[who], P[who].level, J[P[who].job].name, P[who].jp[P[who].job]);
    pspDebugScreenSetXY(4, 7); pspDebugScreenPrintf("HP %d MP %d PA %d MA %d WP %d Spd %d Move %d", u.hp, u.mp, u.pa, u.ma, u.wp, u.speed, u.move);
    for (int i = 0; i < 2; i++) {
      int k = P[who].job*2 + i;
      if (P[who].learned >> k & 1) snprintf(b, sizeof b, "%-16s dikuasai", S[k].name);
      else snprintf(b, sizeof b, "%-16s %d JP", S[k].name, S[k].jp);
      row(6, 10+i*2, pick == i, b);
    }
    for (int i = 0; i < 3; i++) {
      snprintf(b, sizeof b, "%-9s %s", slot[i], I[P[who].equip[i]].name);
      row(6, 15+i*2, pick == 2+i, b);
    }
    text(4, 32, WHITE, "Kiri/kanan job  X pelajari/ganti  O kembali");
  }
}
static void draw_world(void) {
  text(24, 2, YELLOW, "PETA DUNIA - BAB 1");
  int open = cleared < NBATTLE ? cleared : NBATTLE - 1;
  for (int i = 0; i < NBATTLE; i++) {
    if (i) for (int k = 0; k <= 40; k++)     /* jalan */
      rect(B[i-1].wx + (B[i].wx - B[i-1].wx)*k/40, B[i-1].wy + (B[i].wy - B[i-1].wy)*k/40, 3, 3, 0xFF507090);
  }
  for (int i = 0; i < NBATTLE; i++) {
    if (i == battle) rect(B[i].wx-10, B[i].wy-10, 22, 22, YELLOW);
    rect(B[i].wx-7, B[i].wy-7, 16, 16, i < cleared ? 0xFF40C040 : i <= open ? 0xFF3030D0 : 0xFF606060);
  }
  text(4, 29, WHITE, B[battle].name);
  text(4, 32, WHITE, "Kiri/kanan pilih lokasi  X berangkat  O kembali");
}
static void draw(void) {
  begin();
  if (fx_busy()) draw_battle();
  else if (state == TITLE) {
    draw_title(); text(26, 27, WHITE, "Tekan X untuk mulai");
  } else if (state == TALK) {
    const char *s = talk[line];
    for (int row = 14; *s; row++) {       /* bungkus teks */
      int n = strlen(s);
      if (n > 60) { n = 60; while (n > 0 && s[n] != ' ') n--; }
      char b[64]; memcpy(b, s, n); b[n] = 0;
      text(4, row, WHITE, b); s += n; while (*s == ' ') s++;
    }
    text(4, 22, YELLOW, "X lanjut");
  } else if (state == WORLD) draw_world();
  else if (state >= CAMP) draw_camp();
  else draw_battle();
  if (paused) text(30, 0, YELLOW, "- JEDA -");
  flip();
}
static void cursor(int b) {
  if ((b & PSP_CTRL_UP) && cy > 0) cy--;
  if ((b & PSP_CTRL_DOWN) && cy < N-1) cy++;
  if ((b & PSP_CTRL_LEFT) && cx > 0) cx--;
  if ((b & PSP_CTRL_RIGHT) && cx < N-1) cx++;
}
static int look;
static void update(int b) {
  int ok = b & PSP_CTRL_CROSS, no = b & PSP_CTRL_CIRCLE;
  int up = b & PSP_CTRL_UP, down = b & PSP_CTRL_DOWN;
  if (look) { cursor(b); if (no) { look = 0; cx = U[cur].x; cy = U[cur].y; } return; }
  switch (state) {
    case TITLE: if (ok) { who = 0; state = CAMP; } break;
    case CAMP:
      if (up) who = (who+NP+3) % (NP+4);
      if (down) who = (who+1) % (NP+4);
      if (!ok) break;
      note = "";
      if (who < NP) { pick = 0; state = CHAR; }
      else if (who == NP) { ware = 1; state = SHOP; }
      else if (who == NP+1) note = save_game(SAVEFILE) ? "Game tersimpan" : "Gagal menyimpan";
      else if (who == NP+2) note = load_game(SAVEFILE) ? "Game dimuat" : "Tidak ada data yang valid";
      else { battle = cleared < NBATTLE ? cleared : NBATTLE-1; state = WORLD; }
      break;
    case TALK:
      if (ok && !talk[++line]) { if (after) start_turn(); else { who = 0; state = CAMP; } }
      break;
    case WORLD:
      if ((b & PSP_CTRL_LEFT) && battle > 0) battle--;
      if ((b & PSP_CTRL_RIGHT) && battle < cleared && battle < NBATTLE-1) battle++;
      if (ok) { init_game(); fx_sync(); say(B[battle].intro); after = 1; }
      if (no) state = CAMP;
      break;
    case CHAR:
      if (b & PSP_CTRL_LEFT) change_job(who, -1);
      if (b & PSP_CTRL_RIGHT) change_job(who, 1);
      if (up) pick = (pick+4) % 5;
      if (down) pick = (pick+1) % 5;
      if (ok && pick < 2) learn(who, P[who].job*2 + pick);
      if (ok && pick >= 2) cycle_equip(who, pick-2);
      if (no) state = CAMP;
      break;
    case SHOP:
      if (up) ware = ware > 1 ? ware-1 : NITEM-1;
      if (down) ware = ware < NITEM-1 ? ware+1 : 1;
      if (ok) buy(ware);
      if (no) state = CAMP;
      break;
    case MENU:
      if (up) sel = (sel+3) % 4;
      if (down) sel = (sel+1) % 4;
      if (b & PSP_CTRL_TRIANGLE) look = 1;
      if (no && moved && !acted) { U[cur].x = ox; U[cur].y = oy; U[cur].dir = odir; cx = ox; cy = oy; moved = 0; }
      if (!ok) break;
      if (sel == 0 && !moved) { reachable(cur, reach); state = MOVE; }
      else if (sel == 1 && !acted) { skill = ATTACK; state = TARGET; }
      else if (sel == 2 && !acted) { sel = 0; state = SKILLS; }
      else if (sel == 3) state = FACE;
      break;
    case MOVE:
      cursor(b);
      if (no) { state = MENU; cx = U[cur].x; cy = U[cur].y; }
      else if (ok && reach[cy][cx] > 0) {
        ox = U[cur].x; oy = U[cur].y; odir = U[cur].dir;
        move_unit(cur, cx, cy); moved = 1; state = MENU;
        if (winner()) start_turn();
      }
      break;
    case SKILLS:
      if (up || down) sel ^= 1;
      if (no) { state = MENU; sel = 2; }
      else if (ok && U[cur].mp >= S[my_skill(sel)].mp) { skill = my_skill(sel); state = TARGET; }
      break;
    case TARGET:
      cursor(b);
      if (no) { state = MENU; sel = 0; cx = U[cur].x; cy = U[cur].y; }
      else if (ok && valid_target(cur, skill, cx, cy)) {
        act(cur, skill, cx, cy); acted = 1; sel = 3; state = MENU; cx = U[cur].x; cy = U[cur].y;
        if (winner()) start_turn();
      }
      break;
    case FACE:
      if (up) U[cur].dir = NORTH;
      if (down) U[cur].dir = SOUTH;
      if (b & PSP_CTRL_LEFT) U[cur].dir = WEST;
      if (b & PSP_CTRL_RIGHT) U[cur].dir = EAST;
      if (no) state = MENU;
      else if (ok) { end_turn(cur, moved, acted); start_turn(); }
      break;
    case ENEMY:
      if (--timer <= 0) { ai_turn(cur); start_turn(); }
      break;
  }
}
static void frame_logic(int pressed) {
  if ((pressed & PSP_CTRL_START) && state != TITLE) paused = !paused;
  if (!paused) {
    if (!fx_busy()) {
      int actor = cur;
      if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_CIRCLE)) sfx(SFX_SEL);
      update(pressed);
      fx_diff(actor);
    }
    fx_step();
  }
  music(state == MENU || state == MOVE || state == SKILLS || state == TARGET || state == FACE || state == ENEMY);
  draw();
}
int main(void) {
  int th = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0);
  if (th >= 0) sceKernelStartThread(th, 0, 0);
  pspDebugScreenInit();
  audio_start();
  sceCtrlSetSamplingCycle(0);
  SceCtrlData pad;
  unsigned prev = 0;
  reset_progress();
  init_game();
  for (;;) {
    sceCtrlReadBufferPositive(&pad, 1);
    int pressed = pad.Buttons & ~prev; prev = pad.Buttons;
    frame_logic(pressed);
  }
  return 0;
}
