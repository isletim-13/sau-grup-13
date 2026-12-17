/* SORUMLU: Yunus
 * Deadlock tespiti modülü. Thread'lerin hangi kaynağı beklediğini tutup
 * arka plandaki izleyici thread ile döngüsel bekleme var mı kontrol ediyorum. */
#ifndef DEADLOCK_H
#define DEADLOCK_H

/* Her buffer için 3 ayrı kaynağı tek id ile tutmak için 3'lü numaralandırdım */
#define KAYNAK_KILIT(n) ((n) * 3)       /* buffer mutex'i */
#define KAYNAK_BOS(n)   ((n) * 3 + 1)   /* boş yer semaforu (buffer doluysa bekler) */
#define KAYNAK_DOLU(n)  ((n) * 3 + 2)   /* dolu veri semaforu (buffer boşsa bekler) */

void dl_baslat(int thread_sayisi);

/* Hangi thread hangi buffer'dan okuyup hangisine yazıyor bilgisini başta buradan alıyorum */
void dl_rol_tanimla(int thr, const char *ad, int giris, int cikis);

void dl_izleyiciyi_baslat(int aralik_ms);
void dl_izleyiciyi_durdur(void);

/* buffer.c tarafında mutex ve semafor işlemlerinden önce/sonra bunları çağırıyoruz */
void dl_istiyor(int thr, int kaynak);
void dl_aldi(int thr, int kaynak);
void dl_birakti(int thr, int kaynak);   /* mutex'i bırakırken sahibini sıfırlamak için */

int  dl_tespit_sayisi(void);
void dl_ozet_yaz(void);

#endif
