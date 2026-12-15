/* SORUMLU: Fatih */
#include "buffer.h"
#include "deadlock.h"
#include "log.h"

int tampon_kur(Tampon *t, char ad, int kapasite)
{
    (void)t; (void)ad; (void)kapasite;
    /* TODO: malloc, sem_init(bos, kapasite), sem_init(dolu, 0), mutex_init */
    return -1;
}

void tampon_sok(Tampon *t)
{
    (void)t;
    /* TODO: sem_destroy, mutex_destroy, free */
}

int tampon_ekle(Tampon *t, int deger, int thr, atomic_int *dur)
{
    (void)t; (void)deger; (void)thr; (void)dur;
    /* TODO: bos'u bekle -> kilitle -> yaz -> kilit_ac -> dolu'yu arttir */
    return -1;
}

int tampon_al(Tampon *t, int *deger, int thr, atomic_int *dur)
{
    (void)t; (void)deger; (void)thr; (void)dur;
    /* TODO: dolu'yu bekle -> kilitle -> oku -> kilit_ac -> bos'u arttir */
    return -1;
}

int tampon_kilitle(Tampon *t, int thr, atomic_int *dur)
{
    (void)t; (void)thr; (void)dur;
    /* TODO: dl_istiyor -> timedlock dongusu -> dl_aldi -> log "kilidi aldi" */
    return -1;
}

void tampon_kilit_ac(Tampon *t, int thr)
{
    (void)t; (void)thr;
    /* TODO: log "kilidi birakti" -> dl_birakti -> unlock */
}
