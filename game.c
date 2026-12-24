#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "data.h"
#include "bab1.h"
int battle, cleared, jturns;
static const int DX[4] = {0,1,0,-1}, DY[4] = {-1,0,1,0};
const char *const *MAP;
Unit U[NU];
Prog P[NP];
int last_caster, last_cast = -1;
static void resolve(int u);
int gold, own[NITEM];
void reset_progress(void) {
  gold = 150; battle = cleared = 0; memset(own, 0, sizeof own);
  for (int i = 0; i < NP; i++) {
    P[i] = (Prog){.job = HERO[i].job, .level = 1, .learned = 0x155u};  /* skill pertama tiap job */
  }
}
void change_job(int p, int dir) { P[p].job = (P[p].job + dir + NJOB) % NJOB; }
int learn(int p, int sk) {
  if (sk / 2 != P[p].job || (P[p].learned >> sk & 1) || P[p].jp[P[p].job] < S[sk].jp) return 0;
  P[p].jp[P[p].job] -= S[sk].jp; P[p].learned |= 1u << sk;
  return 1;
}
int knows(int u, int sk) { return u < NP && sk / 2 == U[u].job && (P[u].learned >> sk & 1); }
Unit make_hero(int p) {
  const Job *j = &J[P[p].job];
  int up = P[p].level - 1;
  Unit u = {.name = HERO[p].name, .job = P[p].job, .hp = j->hp + 6*up, .mp = j->mp + 2*up,
    .pa = j->pa + up/2, .ma = j->ma + up/2, .wp = j->wp, .range = j->range, .speed = j->speed,
    .move = j->move, .jump = j->jump, .x = B[battle].hx[p], .y = B[battle].hy[p], .dir = NORTH, .mark = HERO[p].mark};
  for (int s = 0; s < 3; s++) {
    const Item *it = &I[P[p].equip[s]];
    u.hp += it->hp; u.mp += it->mp; u.pa += it->pa; u.ma += it->ma;
    u.wp += it->wp; u.speed += it->speed; u.move += it->move;
  }
  u.maxhp = u.hp;
  return u;
}
void init_game(void) {
  for (int i = 0; i < NP; i++) U[i] = make_hero(i);
  for (int i = NP; i < NU; i++) U[i] = B[battle].foe[i-NP];   /* slot kosong hp 0 */
  MAP = B[battle].map; jturns = 0; last_cast = -1;
}
int spare(int item) {
  int n = own[item];
  for (int p = 0; p < NP; p++) for (int s = 0; s < 3; s++) n -= P[p].equip[s] == item;
  return n;
}
int buy(int item) {
  if (item <= 0 || item >= NITEM || gold < I[item].price || own[item] >= NP) return 0;
  gold -= I[item].price; own[item]++;
  return 1;
}
void cycle_equip(int p, int slot) {
  int i = P[p].equip[slot];
  for (;;) {
    i = (i + 1) % NITEM;
    if (i == 0 || (I[i].slot == slot && (spare(i) > 0 || i == P[p].equip[slot]))) break;
  }
  P[p].equip[slot] = i;
}
typedef struct { char tag[4]; int gold, cleared, own[NITEM]; Prog p[NP]; } Save;
int save_game(const char *path) {
  Save s = {.tag = "PDA2", .gold = gold, .cleared = cleared};
  memcpy(s.own, own, sizeof own); memcpy(s.p, P, sizeof P);
  FILE *f = fopen(path, "wb");
  if (!f) return 0;
  int ok = fwrite(&s, sizeof s, 1, f) == 1;
  return fclose(f) == 0 && ok;
}
int load_game(const char *path) {
  Save s;
  FILE *f = fopen(path, "rb");
  if (!f) return 0;
  int ok = fread(&s, sizeof s, 1, f) == 1;
  fclose(f);
  if (!ok || memcmp(s.tag, "PDA2", 4) || s.cleared < 0 || s.cleared > NBATTLE) return 0;
  for (int i = 0; i < NP; i++) {       /* tolak file rusak */
    if (s.p[i].job < 0 || s.p[i].job >= NJOB || s.p[i].level < 1 || s.p[i].level > 99) return 0;
    for (int k = 0; k < 3; k++) if (s.p[i].equip[k] < 0 || s.p[i].equip[k] >= NITEM) return 0;
  }
  gold = s.gold; cleared = s.cleared; memcpy(own, s.own, sizeof own); memcpy(P, s.p, sizeof P);
  return 1;
}
int height(int x, int y) {
  if (x < 0 || y < 0 || x >= N || y >= N) return -1;
  char c = MAP[y][x];
  return (c >= '0' && c <= '9') ? c - '0' : -1;
}
int unit_at(int x, int y) {
  for (int i = 0; i < NU; i++) if (U[i].hp > 0 && U[i].x == x && U[i].y == y) return i;
  return -1;
}
int next_turn(void) {
  for (;;) {
    for (int i = 0; i < NU; i++)
      if (U[i].hp > 0 && U[i].casting && U[i].cct >= 100) resolve(i);
    if (winner()) return -1;
    int best = -1;                      /* urutan array: pemain lebih dulu */
    for (int i = 0; i < NU; i++)
      if (U[i].hp > 0 && !U[i].casting && U[i].ct >= 100 && (best < 0 || U[i].ct > U[best].ct)) best = i;
    if (best >= 0) return best;
    for (int i = 0; i < NU; i++) {
      if (U[i].hp <= 0) continue;
      if (U[i].casting) U[i].cct += S[U[i].cskill].cast;
      else U[i].ct += U[i].speed;
    }
  }
}
/* BFS; team < 0 berarti abaikan unit */
static void bfs(int sx, int sy, int jump, int team, int max, int d[N][N]) {
  int q[N*N], head = 0, tail = 0;
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) d[y][x] = -1;
  d[sy][sx] = 0; q[tail++] = sy*N + sx;
  while (head < tail) {
    int x = q[head] % N, y = q[head] / N; head++;
    if (d[y][x] >= max) continue;
    for (int k = 0; k < 4; k++) {
      int nx = x + DX[k], ny = y + DY[k], h = height(nx, ny);
      if (h < 0 || d[ny][nx] >= 0 || abs(h - height(x, y)) > jump) continue;
      int o = unit_at(nx, ny);
      if (team >= 0 && o >= 0 && U[o].team != team) continue;
      d[ny][nx] = d[y][x] + 1; q[tail++] = ny*N + nx;
    }
  }
}
void reachable(int u, int out[N][N]) {
  bfs(U[u].x, U[u].y, U[u].jump, U[u].team, U[u].move, out);
  for (int i = 0; i < NU; i++) if (i != u && U[i].hp > 0) out[U[i].y][U[i].x] = -1;
}
void move_unit(int u, int x, int y) {
  int d[N][N];
  bfs(U[u].x, U[u].y, U[u].jump, U[u].team, U[u].move, d);
  if (d[y][x] <= 0) return;
  for (int k = 0; k < 4; k++) {         /* arah langkah terakhir */
    int px = x - DX[k], py = y - DY[k];
    if (height(px, py) >= 0 && d[py][px] == d[y][x] - 1 && abs(height(px, py) - height(x, y)) <= U[u].jump) {
      U[u].dir = k; break;
    }
  }
  U[u].x = x; U[u].y = y;
}
static int in_range(int ux, int uy, int range, int x, int y) {
  int d = abs(ux - x) + abs(uy - y);
  if (height(x, y) < 0 || d > range) return 0;
  if (range == 1 && abs(height(ux, uy) - height(x, y)) > 2) return 0;
  return 1;
}
int valid_target(int u, int sk, int x, int y) {
  Unit *a = &U[u];
  int range = sk == ATTACK ? a->range : S[sk].range;
  if (sk != ATTACK && (!knows(u, sk) || a->mp < S[sk].mp)) return 0;
  if (!in_range(a->x, a->y, range, x, y)) return 0;
  if (sk != ATTACK && S[sk].area) {
    for (int i = 0; i < NU; i++)
      if (U[i].hp > 0 && (U[i].team == a->team) == (S[sk].effect != E_SIHIR) &&
          abs(U[i].x - x) + abs(U[i].y - y) <= S[sk].area) return 1;
    return 0;
  }
  int t = unit_at(x, y);
  if (t < 0) return 0;
  if (sk != ATTACK && S[sk].effect == E_TAHAN) return t == u;
  if (sk != ATTACK && S[sk].effect == E_SEMBUH) return U[t].team == a->team;
  return U[t].team != a->team;
}
/* persen: depan 100, samping 125, belakang 150 */
static int facing(int ax, int ay, const Unit *t) {
  int dx = ax - t->x, dy = ay - t->y;
  int dot = dx*DX[t->dir] + dy*DY[t->dir], side = abs(dx*DY[t->dir] - dy*DX[t->dir]);
  return abs(dot) >= side ? (dot > 0 ? 100 : 150) : 125;
}
static int value_of(int effect) {
  for (int i = 0; i < NSKILL; i++) if (S[i].effect == effect) return S[i].value;
  return 0;
}
static int damage(int u, int ax, int ay, int t) {
  int pa = U[u].pa + (U[u].dur[BUFF] ? value_of(E_CURI) : 0);
  int vuln = U[t].dur[VULN] ? value_of(E_SINGKAP) : 0, guard = U[t].dur[GUARD] ? value_of(E_TAHAN) : 0;
  return pa * U[u].wp * facing(ax, ay, &U[t]) * (100 + vuln) / 100 * (100 - guard) / 10000;
}
static void hurt(int t, int n) { U[t].hp = U[t].hp > n ? U[t].hp - n : 0; }
static void heal(int t, int n) { U[t].hp += n; if (U[t].hp > U[t].maxhp) U[t].hp = U[t].maxhp; }
static void effect(int t, int e, int dur, int self) { U[t].dur[e] = dur; U[t].fresh[e] = self; }
static int count_foes(void) {
  int n = 0;
  for (int i = NP; i < NU; i++) n += U[i].hp > 0;
  return n;
}
static void gain(int u, int jp, int xp) {
  if (u >= NP) return;
  Prog *p = &P[u];
  p->jp[U[u].job] += jp; p->exp += xp;
  while (p->exp >= 100) {
    p->exp -= 100; p->level++;
    U[u].maxhp += 6; if (U[u].hp > 0) U[u].hp += 6; U[u].mp += 2;
    if (p->level & 1) { U[u].pa++; U[u].ma++; }
  }
}
/* sihir area mengenai SEMUA unit, termasuk teman */
static void resolve(int u) {
  const Skill *s = &S[U[u].cskill];
  int before = count_foes();
  for (int i = 0; i < NU; i++) {
    if (U[i].hp <= 0 || abs(U[i].x - U[u].tx) + abs(U[i].y - U[u].ty) > s->area) continue;
    int vuln = U[i].dur[VULN] ? value_of(E_SINGKAP) : 0, guard = U[i].dur[GUARD] ? value_of(E_TAHAN) : 0;
    hurt(i, U[u].ma * s->value * (100 + vuln) / 100 * (100 - guard) / 100);
  }
  U[u].casting = 0; last_caster = u; last_cast = U[u].cskill;
  int kills = before - count_foes();
  gain(u, 10*kills, 20*kills);
}
void act(int u, int sk, int x, int y) {
  if (!valid_target(u, sk, x, y)) return;
  Unit *a = &U[u];
  int t = unit_at(x, y);
  if (x != a->x || y != a->y)
    a->dir = abs(x - a->x) > abs(y - a->y) ? (x > a->x ? EAST : WEST) : (y > a->y ? SOUTH : NORTH);
  if (sk != ATTACK) a->mp -= S[sk].mp;
  int before = count_foes();
  if (sk == ATTACK) hurt(t, damage(u, a->x, a->y, t));
  else switch (S[sk].effect) {
    case E_SIHIR:
      a->casting = 1; a->cskill = sk; a->tx = x; a->ty = y; a->cct = 0; break;
    case E_CURI: effect(u, BUFF, S[sk].dur, 1); break;
    case E_SINGKAP: effect(t, VULN, S[sk].dur, 0); break;
    case E_SEMBUH:
      for (int i = 0; i < NU; i++) {
        int d = abs(U[i].x - x) + abs(U[i].y - y);
        if (U[i].hp > 0 && U[i].team == a->team && d <= S[sk].area) heal(i, S[sk].value);
      }
      break;
    case E_TUNDA:
      hurt(t, damage(u, a->x, a->y, t));
      U[t].ct = U[t].ct > S[sk].value ? U[t].ct - S[sk].value : 0; break;
    case E_TAHAN: effect(u, GUARD, S[sk].dur, 1); break;
    case E_KUAT: hurt(t, damage(u, a->x, a->y, t) * S[sk].value / 100); break;
  }
  int kills = before - count_foes();
  gain(u, 20 + 10*kills, 20 + 20*kills);   /* JP dan EXP per aksi + bonus */
}
void end_turn(int u, int moved, int acted) {
  if (u == 0) jturns++;
  U[u].ct -= moved && acted ? 100 : moved || acted ? 80 : 60;
  for (int e = 0; e < 3; e++) {
    if (U[u].fresh[e]) U[u].fresh[e] = 0;
    else if (U[u].dur[e] > 0) U[u].dur[e]--;
  }
}
int winner(void) {
  const Battle *b = &B[battle];
  if (U[0].hp <= 0 || (b->goal == G_PROTECT && U[1].hp <= 0)) return -1;
  if (b->goal == G_REACH && U[0].x == b->gx && U[0].y == b->gy) return 1;
  if (b->goal == G_PROTECT && jturns >= b->turns) return 1;
  for (int i = 0; i < NU; i++) if (U[i].team == 1 && U[i].hp > 0) return 0;
  return 1;
}
void ai_turn(int u) {
  int r[N][N], best = -1, bx = U[u].x, by = U[u].y, bt = -1, moved = 0;
  int ox = U[u].x, oy = U[u].y;
  reachable(u, r);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
    if (r[y][x] < 0) continue;
    for (int t = 0; t < NU; t++) {
      if (U[t].hp <= 0 || U[t].team == U[u].team || !in_range(x, y, U[u].range, U[t].x, U[t].y)) continue;
      int sc = (damage(u, x, y, t) >= U[t].hp ? 100000 : 0) + (1000 - U[t].hp)*200 + facing(x, y, &U[t]);
      if (sc > best) { best = sc; bx = x; by = y; bt = t; }
    }
  }
  if (bt < 0) {
    int near = 999;
    for (int t = 0; t < NU; t++) {
      if (U[t].hp <= 0 || U[t].team == U[u].team) continue;
      int d[N][N];
      bfs(U[t].x, U[t].y, U[u].jump, -1, 99, d);
      for (int y = 0; y < N; y++) for (int x = 0; x < N; x++)
        if (r[y][x] >= 0 && d[y][x] >= 0 && d[y][x] < near) { near = d[y][x]; bx = x; by = y; }
    }
  }
  if (bx != ox || by != oy) { move_unit(u, bx, by); moved = 1; }
  if (bt >= 0) act(u, ATTACK, U[bt].x, U[bt].y);
  end_turn(u, moved, bt >= 0);
}
