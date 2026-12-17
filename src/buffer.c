/* SORUMLU: Fatih */
#include <errno.h>
#include <stdlib.h>
#include <time.h>
#include "buffer.h"
#include "deadlock.h"
#include "log.h"
#include "metrics.h"
#include "common/utils.h"

#define KONTROL_ARALIGI_NS (50L * 1000000L)   /* beklerken 50 ms de bir bitti mi diyei bak */

int tampon_kur(Tampon *t, char ad, int kapasite)
{
    t->veri = malloc(sizeof(int) * (size_t)kapasite);
    if (t->veri == NULL)
        return -1;
    t->ad = ad;
    t->no = ad - 'A';
    t->kapasite = kapasite;
    t->adet = t->bas = t->son = 0;
    if (sem_init(&t->bos, 0, (unsigned)kapasite) != 0 ||   /* başta hepsi boş */
        sem_init(&t->dolu, 0, 0) != 0 ||                   /* başta hiç veri yok */
        pthread_mutex_init(&t->kilit, NULL) != 0) {
        free(t->veri);
        return -1;
    }
    return 0;
}

void tampon_sok(Tampon *t)
{
    sem_destroy(&t->bos);
    sem_destroy(&t->dolu);
    pthread_mutex_destroy(&t->kilit);
    free(t->veri);
}

/* Şimdiden 50 ms sonrasının mutlak zamanı timedwait/timedlock içinn */
static void kontrol_zamani(struct timespec *z)
{
    clock_gettime(CLOCK_REALTIME, z);
    z->tv_nsec += KONTROL_ARALIGI_NS;
    if (z->tv_nsec >= 1000000000L) {
        z->tv_sec++;
        z->tv_nsec -= 1000000000L;
    }
}

/* Semaforu al 50 ms de bir *dur'a bakar, böylece program
 * biterken takılı kalan threadd olmaz.  */
static int semafor_al(sem_t *s, int kaynak, int thr, atomic_int *dur)
{
    if (sem_trywait(s) == 0) {              /* hızlı yol beklemeden alınır */
        olcum_bekledi(thr, 0);
        return 0;
    }
    long long bas = simdi_us();
    dl_istiyor(thr, kaynak);                /* izleyiciye bekliyorum der */
    for (;;) {
        if (atomic_load(dur)) {             /* program bitiyor yarım kalan beklemeyi de say */
            olcum_bekledi(thr, (long)(simdi_us() - bas));
            return -1;
        }
        struct timespec z;
        kontrol_zamani(&z);
        if (sem_timedwait(s, &z) == 0)
            break;
        if (errno != ETIMEDOUT && errno != EINTR)
            return -1;
    }
    dl_aldi(thr, kaynak);
    olcum_bekledi(thr, (long)(simdi_us() - bas));
    return 0;
}

int tampon_yer_bekle(Tampon *t, int thr, atomic_int *dur)
{
    return semafor_al(&t->bos, KAYNAK_BOS(t->no), thr, dur);
}

int tampon_veri_bekle(Tampon *t, int thr, atomic_int *dur)
{
    return semafor_al(&t->dolu, KAYNAK_DOLU(t->no), thr, dur);
}

void tampon_yer_ver(Tampon *t)  { sem_post(&t->bos); }
void tampon_veri_ver(Tampon *t) { sem_post(&t->dolu); }

int tampon_kilitle(Tampon *t, int thr, const char *kim, atomic_int *dur)
{
    int kaynak = KAYNAK_KILIT(t->no);

    if (pthread_mutex_trylock(&t->kilit) == 0) {       /* hızlı yol :)  :|  :( */
        dl_aldi(thr, kaynak);
        olcum_bekledi(thr, 0);
    } else {
        long long bas = simdi_us();
        dl_istiyor(thr, kaynak);
        for (;;) {
            if (atomic_load(dur)) {         /* program bitiyor, yarım kalan beklemeyi de say */
                olcum_bekledi(thr, (long)(simdi_us() - bas));
                return -1;
            }
            struct timespec z;
            kontrol_zamani(&z);
            int sonuc = pthread_mutex_timedlock(&t->kilit, &z);
            if (sonuc == 0)
                break;
            if (sonuc != ETIMEDOUT)
                return -1;
        }
        dl_aldi(thr, kaynak);
        olcum_bekledi(thr, (long)(simdi_us() - bas));
    }
    log_kilit(kim, t->ad, 1);
    return 0;
}

void tampon_kilit_ac(Tampon *t, int thr, const char *kim)
{
    log_kilit(kim, t->ad, 0);
    /* dl_birakti unlocktan önce çağrılmalı. */
    dl_birakti(thr, KAYNAK_KILIT(t->no));
    pthread_mutex_unlock(&t->kilit);
}

/*  çağıran kilidi tutuyor olmalı */
void tampon_yaz_kilitli(Tampon *t, int deger)
{
    t->veri[t->son] = deger;
    t->son = (t->son + 1) % t->kapasite;     /* sona gelince başa dön */
    t->adet++;
}

int tampon_oku_kilitli(Tampon *t)
{
    int deger = t->veri[t->bas];
    t->bas = (t->bas + 1) % t->kapasite;
    t->adet--;
    return deger;
}

int tampon_ekle(Tampon *t, int deger, int thr, const char *kim, atomic_int *dur)
{
    if (tampon_yer_bekle(t, thr, dur) != 0)         /* 1) yer varsa bekle */
        return -1;
    if (tampon_kilitle(t, thr, kim, dur) != 0)      /* tek kişi girsin */
        return -1;
    tampon_yaz_kilitli(t, deger);                   /*    kritik bölgesi */
    tampon_kilit_ac(t, thr, kim);
    tampon_veri_ver(t);                             /* tüketiciyi uyandır */
    return 0;
}

int tampon_al(Tampon *t, int *deger, int thr, const char *kim, atomic_int *dur)
{
    if (tampon_veri_bekle(t, thr, dur) != 0)        /*  veri varsa bekle */
        return -1;
    if (tampon_kilitle(t, thr, kim, dur) != 0)
        return -1;
    *deger = tampon_oku_kilitli(t);                 /*   kritik bolgesi */
    tampon_kilit_ac(t, thr, kim);
    tampon_yer_ver(t);                              /*  üreticiyi uyandırır */
    return 0;
}
