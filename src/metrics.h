/* SORUMLU: Yunus
 * Performans olcumleri:
 *   verim (throughput)       = toplam tuketilen / saniye
 *   ortalama bekleme suresi  = semafor beklemelerinin ortalamasi
 *   bloke olma suresi        = thread basina toplam bekleme
 *   kilitlenme sikligi       = tespit sayisi / dakika
 *   CPU kullanimi (istege bagli) = getrusage */
#ifndef METRICS_H
#define METRICS_H

void olcum_baslat(int thread_sayisi);
void olcum_uretti(int thr);
void olcum_tuketti(int thr);
void olcum_bekledi(int thr, long ms);
void olcum_kilitlenme(void);
void olcum_rapor(int sure_sn);   /* program sonunda ozet tablo basar */

#endif
