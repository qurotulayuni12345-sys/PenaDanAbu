#include <assert.h>
#include <stdio.h>
#include "game.h"
int main(void) {
  reset_progress(); init_game();
  for (int i = 0; i < NU; i++) if (U[i].hp > 0) assert(height(U[i].x, U[i].y) >= 0 && unit_at(U[i].x, U[i].y) == i);
  U[4].x = 3; U[4].y = 6; U[4].dir = SOUTH;      /* Julian di selatan = depan */
  act(0, ATTACK, 3, 6); assert(U[4].hp == 45 - 24);
  U[4].dir = NORTH; U[4].hp = 26; act(0, ATTACK, 3, 6); assert(U[4].hp == 0);   /* belakang: 36 */
  init_game(); U[0].hp = 10; act(1, 2, 3, 7); assert(U[0].hp == 45 && U[1].mp == 34);
  assert(!valid_target(2, 5, 4, 6));             /* belum dipelajari */
  P[2].jp[2] = 60; assert(learn(2, 5) && P[2].jp[2] == 0);
  act(2, 5, 4, 6); assert(P[2].jp[2] == 20); end_turn(2, 0, 1); assert(U[2].dur[GUARD] == 1);
  end_turn(2, 0, 0); assert(U[2].dur[GUARD] == 0);
  reset_progress(); change_job(0, 3); /* Pemanah */
  init_game();
  U[4].x = 3; U[4].y = 3; assert(valid_target(0, ATTACK, 3, 3) && valid_target(0, 6, 3, 3));
  act(0, 6, 3, 3); assert(U[4].hp == 45 - 30);
  reset_progress(); change_job(1, 3); init_game();    /* Mila -> Penyihir */
  U[4].x = 2; U[4].y = 4; act(1, 8, 2, 4); assert(U[1].casting && U[4].hp == 45);
  int w = next_turn(); while (U[1].casting) { end_turn(w, 0, 0); w = next_turn(); }
  assert(U[4].hp == 45 - 32 && last_cast == 8);
  init_game();
  P[0].exp = 90; U[4].x = 3; U[4].y = 6; act(0, ATTACK, 3, 6); assert(P[0].level == 2 && U[0].maxhp == 76);
  reset_progress();                               /* toko dan simpan */
  assert(buy(4) && gold == 50 && !buy(6));
  cycle_equip(0, 1); assert(P[0].equip[1] == 4 && make_hero(0).hp == 85);
  cycle_equip(1, 1); assert(P[1].equip[1] == 0);  /* stok habis */
  assert(save_game("/tmp/save.dat")); reset_progress();
  assert(load_game("/tmp/save.dat") && gold == 50 && own[4] == 1 && P[0].equip[1] == 4);
  assert(!load_game("/tmp/tidak-ada"));
  reset_progress(); battle = 1; init_game();      /* capai petak */
  assert(!winner()); U[0].x = 6; U[0].y = 0; assert(winner() == 1);
  battle = 2; init_game(); for (int i = 0; i < 6; i++) end_turn(0, 0, 0);
  assert(winner() == 1); U[1].hp = 0; assert(winner() == -1);
  for (int k = 0; k < NBATTLE; k++) {             /* semua unit di petak sah, lalu simulasi */
    reset_progress(); battle = k; init_game();
    for (int i = 0; i < NU; i++) if (U[i].hp > 0) assert(height(U[i].x, U[i].y) >= 0 && unit_at(U[i].x, U[i].y) == i);
    int n = 0;
    while (!winner() && n < 500) { int w = next_turn(); if (w >= 0) ai_turn(w); n++; }
    printf("pertarungan %d: hasil=%d HP %d %d %d\n", k+1, winner(), U[0].hp, U[1].hp, U[2].hp);
  }
  reset_progress(); change_job(1, 3); init_game();    /* sihir sendiri tidak menghidupkan lagi */
  P[1].exp = 90; U[1].hp = 5; U[4].x = 2; U[4].y = 6; act(1, 8, 2, 6); assert(U[1].casting);
  { int v = next_turn(); while (v >= 0 && U[1].casting) { end_turn(v, 0, 0); v = next_turn(); } }
  assert(U[1].hp == 0);
  reset_progress();                               /* tamatkan bab: simpan/muat di tiap langkah */
  for (int k = 0; k < NBATTLE; k++) {
    battle = k; init_game();
    for (int n = 0; n < 500 && !winner(); n++) { int v = next_turn(); if (v >= 0) ai_turn(v); }
    assert(winner() == 1); cleared = k + 1; gold += REWARD;
    Prog before = P[0]; int g0 = gold;
    assert(save_game("/tmp/save.dat")); reset_progress(); assert(load_game("/tmp/save.dat"));
    assert(cleared == k + 1 && gold == g0 && P[0].exp == before.exp && P[0].level == before.level && P[0].jp[0] == before.jp[0]);
  }
  puts("Bab 1 tamat, simpan/muat cocok");
  reset_progress(); init_game();                  /* AI lawan AI */
  int turns = 0;
  while (!winner() && turns < 500) { int w = next_turn(); if (w >= 0) ai_turn(w); turns++; }
  printf("hasil=%d giliran=%d HP:", winner(), turns);
  for (int i = 0; i < NU; i++) printf(" %d", U[i].hp);
  puts("\nSemua tes lolos");
  assert(winner());
  return 0;
}
