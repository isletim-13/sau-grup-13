/* SORUMLU: Ramazan */
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <time.h>
#include "utils.h"

void satir_temizle(char *satir)
{
    /* Önce satır sonundaki yorumu kesip atıyorum */
    char *yorum = strstr(satir, "//");
    if (yorum != NULL)
        *yorum = '\0';

    /* Boşlukları temizlemek için dolu karakterleri başa doğru kaydırıyoruz burada */
    char *yaz = satir;
    for (char *oku = satir; *oku != '\0'; oku++)
        if (!isspace((unsigned char)*oku))
            *yaz++ = *oku;
    *yaz = '\0';
}

void bekle_ms(int ms)
{
    struct timespec kalan, istenen;
    istenen.tv_sec  = ms / 1000;
    istenen.tv_nsec = (long)(ms % 1000) * 1000000L;
    /* Araya bir sinyal girip beklemeyi bölerse, kalan süre kadar tekrar bekletiyoruz burada da */
    while (nanosleep(&istenen, &kalan) == -1 && errno == EINTR)
        istenen = kalan;
}

/* Çakışma olmaması için başlangıç zamanını yalnızca ilk çağrıda bir kez kaydediyorum */
static struct timespec sifir_noktasi;
static pthread_once_t  bir_kez = PTHREAD_ONCE_INIT;

static void sifir_ayarla(void)
{
    clock_gettime(CLOCK_MONOTONIC, &sifir_noktasi);
}

long long simdi_us(void)
{
    struct timespec t;
    pthread_once(&bir_kez, sifir_ayarla);
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)(t.tv_sec - sifir_noktasi.tv_sec) * 1000000LL +
           (t.tv_nsec - sifir_noktasi.tv_nsec) / 1000;
}

long simdi_ms(void)
{
    return (long)(simdi_us() / 1000);
}
