/* SORUMLU: Yunus
 * Kilitlenme tespiti: bekleme grafigi (wait-for graph).
 *   - Her kaynagin (tampon kilidinin) su an kimde oldugu tutulur.
 *   - Her thread'in su an hangi kaynagi bekledigi tutulur.
 *   - Izleyici thread belirli araliklarla grafigi kurar:
 *       T1 bekliyor R, R'yi tutan T2  ->  kenar T1 -> T2
 *     Grafikte dongu varsa = kilitlenme (circular wait).
 *   - Ayrica: esik suresinden uzun bekleyen = bloke thread,
 *     ayni kaynagi bekleyen sayisi = kaynak cekismesi. */
#ifndef DEADLOCK_H
#define DEADLOCK_H

void dl_baslat(int thread_sayisi, int kaynak_sayisi);
void dl_izleyiciyi_baslat(int aralik_ms);
void dl_izleyiciyi_durdur(void);

/* buffer.c bu uc fonksiyonu kilit etrafinda cagirir */
void dl_istiyor (int thr, int kaynak);
void dl_aldi    (int thr, int kaynak);
void dl_birakti (int thr, int kaynak);

int  dl_tespit_sayisi(void);

#endif
