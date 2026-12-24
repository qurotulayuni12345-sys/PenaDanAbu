#ifndef GAME_H
#define GAME_H
#define N 8
#define NU 7
#define NBATTLE 3
#define NP 3
#define NJOB 5
#define NSKILL (NJOB*2)
#define NITEM 10
#define REWARD 200
typedef struct { const char *name; int slot, price, hp, mp, pa, ma, wp, speed, move; } Item;
enum { NORTH, EAST, SOUTH, WEST };
#define ATTACK (-1)
enum { E_CURI, E_SINGKAP, E_SEMBUH, E_TUNDA, E_TAHAN, E_KUAT, E_SIHIR };
enum { BUFF, VULN, GUARD };
typedef struct {
  const char *name; int team, hp, maxhp, mp, pa, ma, wp, range, speed, move, jump, x, y, dir, ct;
  int dur[3], fresh[3], job;
  int casting, cskill, tx, ty, cct;
  char mark;
} Unit;
typedef struct { const char *name; int mp, range, area, effect, value, dur, jp, cast; } Skill;
typedef struct { const char *name; int hp, mp, pa, ma, wp, range, speed, move, jump; } Job;
typedef struct { int level, exp, equip[3], job, jp[NJOB]; unsigned learned; } Prog;
extern Unit U[NU];
extern const Skill S[NSKILL];
extern const Job J[NJOB];
extern Prog P[NP];
void reset_progress(void);
void change_job(int p, int dir);
int learn(int p, int sk);              /* 1 jika berhasil */
int knows(int u, int sk);
extern const char *const *MAP;
enum { G_ALL, G_REACH, G_PROTECT };
typedef struct {
  const char *name; int goal, gx, gy, turns, wx, wy;
  const char *map[N]; int hx[NP], hy[NP];
  Unit foe[NU-NP];
  const char *intro[12], *win[6];
} Battle;
extern const Battle B[NBATTLE];
extern int battle, cleared, jturns;     /* jturns = giliran Julian */
void init_game(void);
extern const Item I[NITEM];
extern int gold, own[NITEM];
Unit make_hero(int p);
int buy(int item);
int spare(int item);                    /* jumlah yang belum dipakai */
void cycle_equip(int p, int slot);
int save_game(const char *path);        /* 1 jika berhasil */
int load_game(const char *path);
int height(int x, int y);               /* -1 = tidak bisa dilewati */
int unit_at(int x, int y);
int next_turn(void);                    /* -1 = pertarungan selesai */
extern int last_caster, last_cast;
void reachable(int u, int out[N][N]);   /* jumlah langkah, -1 = tidak */
void move_unit(int u, int x, int y);
int valid_target(int u, int sk, int x, int y);
void act(int u, int sk, int x, int y);
void end_turn(int u, int moved, int acted);
int winner(void);                       /* 1 menang, -1 kalah, 0 lanjut */
void ai_turn(int u);
#endif
