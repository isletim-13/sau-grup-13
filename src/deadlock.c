/* SORUMLU: Yunus */
#include "deadlock.h"
#include "log.h"
#include "metrics.h"

void dl_baslat(int thread_sayisi, int kaynak_sayisi)
{
    (void)thread_sayisi; (void)kaynak_sayisi;
    /* TODO: tutan[kaynak] = -1, bekledigi[thread] = -1, kendi mutex'i */
}

void dl_izleyiciyi_baslat(int aralik_ms)
{
    (void)aralik_ms;
    /* TODO: pthread_create ile izleyici; her turda dongu ara (DFS) */
}

void dl_izleyiciyi_durdur(void)
{
    /* TODO: izleyiciye dur de, join et */
}

void dl_istiyor(int thr, int kaynak)  { (void)thr; (void)kaynak; /* TODO */ }
void dl_aldi(int thr, int kaynak)     { (void)thr; (void)kaynak; /* TODO */ }
void dl_birakti(int thr, int kaynak)  { (void)thr; (void)kaynak; /* TODO */ }

int dl_tespit_sayisi(void)
{
    return 0;   /* TODO */
}
