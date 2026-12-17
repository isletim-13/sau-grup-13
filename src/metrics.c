/* SORUMLU: Yunus */
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include "config.h"
#include "metrics.h"
#include "common/utils.h"

#define BLOKE_ESIGI_US 1000    /* 1 ms altındaki normal kilit geçişlerini bloke saymamak için eşik koydum */

static pthread_mutex_t kilit = PTHREAD_MUTEX_INITIALIZER;
static int  thread_say;
static char adlar[MAX_THREAD][AD_UZUNLUK];
static long uretilen[MAX_THREAD], tuketilen[MAX_THREAD];
static long edinim[MAX_THREAD];          /* ortalama hesaplamak için toplam mutex/semafor alma sayısı */
static long bekleme_us[MAX_THREAD];
static long bloke_us[MAX_THREAD];        /* sadece eşiği aşan beklemelerin toplamı (us) */
static long bloke_olay[MAX_THREAD];
static int  kilitlenme_say;
static long long baslangic_us;

void olcum_baslat(int thread_sayisi)
{
    pthread_mutex_lock(&kilit);
    thread_say = thread_sayisi;
    kilitlenme_say = 0;
    baslangic_us = simdi_us();
    pthread_mutex_unlock(&kilit);
}

void olcum_adlandir(int thr, const char *ad)
{
    pthread_mutex_lock(&kilit);
    strncpy(adlar[thr], ad, AD_UZUNLUK - 1);
    adlar[thr][AD_UZUNLUK - 1] = '\0';
    pthread_mutex_unlock(&kilit);
}

void olcum_uretti(int thr)
{
    pthread_mutex_lock(&kilit);
    uretilen[thr]++;
    pthread_mutex_unlock(&kilit);
}

void olcum_tuketti(int thr)
{
    pthread_mutex_lock(&kilit);
    tuketilen[thr]++;
    pthread_mutex_unlock(&kilit);
}

void olcum_bekledi(int thr, long mikrosaniye)
{
    pthread_mutex_lock(&kilit);
    edinim[thr]++;
    bekleme_us[thr] += mikrosaniye;
    if (mikrosaniye >= BLOKE_ESIGI_US) {
        bloke_us[thr] += mikrosaniye;
        bloke_olay[thr]++;
    }
    pthread_mutex_unlock(&kilit);
}

void olcum_kilitlenme(void)
{
    pthread_mutex_lock(&kilit);
    kilitlenme_say++;
    pthread_mutex_unlock(&kilit);
}

void olcum_rapor(int planlanan_sure_sn)
{
    pthread_mutex_lock(&kilit);

    double gercek_sn = (double)(simdi_us() - baslangic_us) / 1e6;
    long top_uret = 0, top_tuket = 0, top_edinim = 0, top_bekleme = 0;
    for (int i = 0; i < thread_say; i++) {
        top_uret += uretilen[i];
        top_tuket += tuketilen[i];
        top_edinim += edinim[i];
        top_bekleme += bekleme_us[i];
    }

    /* Toplam CPU süresini (user + sys) almak için getrusage kullandım */
    struct rusage r;
    getrusage(RUSAGE_SELF, &r);
    double cpu_sn = r.ru_utime.tv_sec + r.ru_utime.tv_usec / 1e6 +
                    r.ru_stime.tv_sec + r.ru_stime.tv_usec / 1e6;

    printf("\n================ PERFORMANS RAPORU ================\n");
    printf("Planlanan süre         : %d sn (gerçek: %.2f sn)\n", planlanan_sure_sn, gercek_sn);
    printf("Toplam üretilen        : %ld\n", top_uret);
    printf("Toplam tüketilen       : %ld\n", top_tuket);
    printf("Verim (throughput)     : %.1f öğe/sn\n", top_tuket / gercek_sn);
    printf("Ortalama bekleme süresi: %.3f ms (%ld kilit/semafor edinimi)\n",
           top_edinim ? top_bekleme / 1000.0 / top_edinim : 0.0, top_edinim);
    printf("Kilitlenme tespiti     : %d (dakikada %.2f)\n", kilitlenme_say,
           kilitlenme_say / (gercek_sn / 60.0));
    printf("CPU kullanımı          : %%%.1f (tek çekirdek = %%100)\n", 100.0 * cpu_sn / gercek_sn);

    printf("\n%-8s %10s %10s %12s %11s %12s\n", "Thread", "Uretilen", "Tuketilen",
           "Bloke(ms)", "Bloke olay", "Ort.bkl(ms)");
    for (int i = 0; i < thread_say; i++)
        printf("%-8s %10ld %10ld %12.1f %11ld %12.3f\n", adlar[i], uretilen[i], tuketilen[i],
               bloke_us[i] / 1000.0, bloke_olay[i],
               edinim[i] ? bekleme_us[i] / 1000.0 / edinim[i] : 0.0);
    printf("===================================================\n");

    pthread_mutex_unlock(&kilit);
}
