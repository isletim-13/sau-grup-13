/* SORUMLU: Yunus
 * Simülasyon boyunca throughput, bekleme/bloke süreleri, deadlock sayısı ve
 * CPU kullanımını toplayıp program sonunda tablo olarak basmak için yazdım. */
#ifndef METRICS_H
#define METRICS_H

void olcum_baslat(int thread_sayisi);
void olcum_adlandir(int thr, const char *ad);
void olcum_uretti(int thr);
void olcum_tuketti(int thr);
void olcum_bekledi(int thr, long mikrosaniye);   /* mutex veya semafor bekledikten sonra geçen süreyi ekler */
void olcum_kilitlenme(void);
void olcum_rapor(int planlanan_sure_sn);

#endif
