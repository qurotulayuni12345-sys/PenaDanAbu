#ifndef FX_H
#define FX_H
enum { SFX_NONE, SFX_SEL, SFX_HIT, SFX_HEAL, SFX_MAGIC };
void rect(int x, int y, int w, int h, unsigned c);   /* dari main.c */
void audio_start(void);
void audio_mix(void *buf, unsigned int n, void *user);
void sfx(int id);
void music(int track);                  /* 0 judul/menu, 1 pertarungan */
void fx_sync(void);                     /* panggil setelah init_game */
void fx_diff(int actor);                /* deteksi gerak, serangan, skill */
int fx_busy(void);
void fx_step(void);
void draw_units(int cur);
void draw_title(void);
#endif
