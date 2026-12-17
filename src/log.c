/* SORUMLU: Yunus */
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include "log.h"
#include "common/utils.h"

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
static int log_seviye = 2;

void log_baslat(int seviye)
{
    log_seviye = seviye;
    simdi_ms();          /* ilk çağrıda başlangıç zamanını sıfırlasın diye burada boş çağırdım */
}

/* Thread'ler aynı anda printf yapıp satırları birbirine karıştırmasın diye mutex ile kilitledim */
static void satir_yaz(const char *bicim, va_list arg)
{
    pthread_mutex_lock(&log_mutex);
    printf("[%7ld ms] ", simdi_ms());
    vprintf(bicim, arg);
    putchar('\n');
    pthread_mutex_unlock(&log_mutex);
}

void log_yaz(const char *bicim, ...)
{
    va_list arg;
    va_start(arg, bicim);
    satir_yaz(bicim, arg);
    va_end(arg);
}

void log_olay(const char *bicim, ...)
{
    if (log_seviye < 1)
        return;
    va_list arg;
    va_start(arg, bicim);
    satir_yaz(bicim, arg);
    va_end(arg);
}

void log_kilit(const char *kim, char tampon, int aldi_mi)
{
    if (log_seviye < 2)
        return;
    log_yaz("%s, %c tamponunun kilidini %s", kim, tampon, aldi_mi ? "aldı" : "bıraktı");
}
