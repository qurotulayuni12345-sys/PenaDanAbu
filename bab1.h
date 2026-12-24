/* BAB 1 - peta, musuh, tujuan, dialog. Hanya di-include oleh game.c */
#define FOE_(n,mk,h,pa_,wp_,rg,spd,mv,px,py) {.name=n,.mark=mk,.team=1,.hp=h,.maxhp=h,.pa=pa_,.ma=2,\
  .wp=wp_,.range=rg,.speed=spd,.move=mv,.jump=2,.x=px,.y=py,.dir=SOUTH}
const Battle B[NBATTLE] = {
{ .name = "Gang Belakang Varn", .goal = G_ALL, .wx = 90, .wy = 190,
  .map = {"T221122T","221111P2","11100111","T100001T","T10P001T","11000111","1P111122","T111112T"},
  .hx = {3,2,4}, .hy = {7,7,6},
  .foe = {FOE_("Kepala Penagih",'K',70,5,5,1,5,3,4,0), FOE_("Penagih A",'A',45,4,4,1,7,4,3,1),
          FOE_("Penagih B",'B',40,4,4,4,7,3,6,0)},
  .intro = {
   "Narator: Varn, kota bengkel. Pajak naik, roda-roda mulai berhenti.",
   "Mila: Julian, kau basah kuyup. Masih mengantar paket untuk Pak Oswin?",
   "Julian: Yang terakhir hari ini. Obatmu laku?",
   "Mila: Tidak ada yang sanggup membeli.",
   "Kepala Penagih: Pajak bulan ini! Kalau tak ada uang, obat itu kami sita.",
   "Julian: Hukum kerajaan melarang menyita alat penyembuh.",
   "Kepala Penagih: Hukum? Di sini hukumnya Tuan Harrow.",
   "Bram: Cukup. Sentuh mereka, kau berurusan denganku.",
   "Kepala Penagih: Hajar ketiganya!",
   "Julian: Mila, tetap di belakang. Aku akan membaca gerak mereka."},
  .win = {
   "Kepala Penagih: Kalian akan menyesal. Tiup peluitnya!",
   "Bram: Mereka memanggil bantuan.",
   "Mila: Julian, lihat! Langit di arah bengkel memerah.",
   "Julian: Pak Oswin... Lari!"} },
{ .name = "Bengkel Terbakar", .goal = G_REACH, .gx = 6, .gy = 0, .wx = 230, .wy = 110,
  .map = {"TTTTTT1T","T11P111T","111P1111","1P111P11","11111111","P11P1111","11111P11","T111111T"},
  .hx = {2,1,3}, .hy = {7,7,7},
  .foe = {FOE_("Tangan Kelabu",'T',35,3,4,1,6,3,1,1), FOE_("Tangan Kelabu",'T',35,3,4,1,6,3,5,2),
          FOE_("Tangan Kelabu",'T',35,3,4,1,6,3,3,4), FOE_("Tangan Kelabu",'T',35,3,4,1,6,3,6,3)},
  .intro = {
   "Pak Oswin: Mereka mencari Lembar Arven. Bawa, dan jangan menoleh!",
   "Julian: Pintu belakang! Semua ikuti aku."},
  .win = {"Julian: Ini peninggalan Ayah... dan mereka membakar rumah kita demi ini."} },
{ .name = "Lembah Hale", .goal = G_PROTECT, .turns = 6, .wx = 380, .wy = 160,
  .map = {"22111122","21111112","11100111","11000011","11100111","P111111P","22111122","22211222"},
  .hx = {3,3,4}, .hy = {6,7,6},
  .foe = {FOE_("Tangan Kelabu",'T',35,3,4,1,6,3,1,0), FOE_("Tangan Kelabu",'T',35,3,4,1,6,3,6,0),
          FOE_("Tangan Kelabu",'T',35,3,4,1,6,3,3,1), FOE_("Pemanah Kelabu",'P',30,3,3,4,6,3,4,0)},
  .intro = {
   "Hale: Aku hanya petani. Pergilah.",
   "Julian: Mereka sudah di sini. Lindungi Mila!"},
  .win = {
   "Julian: Petani tidak memegang pedang seperti itu. Sampai kapan bersembunyi?",
   "Narator: Malam itu Mila diculik dari pondok. Julian mengejar, terlambat.",
   "Hale: Namaku Edric. Aku ikut."} }
};
