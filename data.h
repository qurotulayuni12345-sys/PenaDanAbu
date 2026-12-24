/* TABEL DATA - ubah angka di sini. Hanya di-include oleh game.c */
const Job J[NJOB] = {
 /* nama      HP MP PA MA WP jangkauan speed move jump */
 {"Pencatat", 70,30, 6,6,4,1, 8,4,2},
 {"Peracik",  55,40, 3,7,3,1, 7,4,2},
 {"Penjaga",  95,10, 8,2,5,1, 6,3,2},
 {"Pemanah",  60,16, 5,3,4,4, 7,3,2},
 {"Penyihir", 50,50, 3,8,3,1, 6,3,2}};
/* 2 skill per job, urut sesuai J */
const Skill S[NSKILL] = {
 /* nama            MP jangkauan area efek     nilai durasi JP */
 {"Catat",           6,4,0, E_CURI,   2,3, 40},
 {"Singkap",         8,4,0, E_SINGKAP,30,3, 60},
 {"Ramuan Lempar",   6,4,0, E_SEMBUH, 35,0, 40},
 {"Uap Penawar",    12,3,1, E_SEMBUH, 20,0, 80},
 {"Hantam Perisai",  4,1,0, E_TUNDA,  30,0, 40},
 {"Pasang Badan",    6,0,0, E_TAHAN,  50,1, 60},
 {"Bidik Jitu",      8,5,0, E_KUAT,  150,0, 60},
 {"Paku Kaki",       6,4,0, E_TUNDA,  40,0, 40},
 /* kolom terakhir = kecepatan rapal (0 = langsung) */
 {"Percik Api",      8,4,1, E_SIHIR,   4,0, 40, 34},
 {"Badai Es",       18,4,2, E_SIHIR,   6,0,120, 20}};
static const struct { const char *name; int job; char mark; } HERO[NP] = {
 {"Julian",0,'J'}, {"Mila",1,'M'}, {"Bram",2,'R'}};

/* slot: 0 senjata, 1 baju, 2 aksesori. Item 0 = kosong */
const Item I[NITEM] = {
 /* nama           slot harga HP MP PA MA WP speed move */
 {"(kosong)",        -1,  0,   0, 0, 0,0, 0,0,0},
 {"Belati Besi",      0,100,   0, 0, 0,0, 1,0,0},
 {"Tongkat Bara",     0,150,   0, 0, 0,2, 0,0,0},
 {"Pedang Bengkel",   0,250,   0, 0, 0,0, 2,0,0},
 {"Rompi Kulit",      1,100,  15, 0, 0,0, 0,0,0},
 {"Jubah Tenun",      1,200,  10,15, 0,0, 0,0,0},
 {"Zirah Pelat",      1,300,  35, 0, 0,0, 0,0,0},
 {"Cincin Tembaga",   2,200,   0, 0, 1,1, 0,0,0},
 {"Sepatu Angin",     2,250,   0, 0, 0,0, 0,0,1},
 {"Gelang Gerak",     2,300,   0, 0, 0,0, 0,1,0}};
