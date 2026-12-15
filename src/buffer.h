/* SORUMLU: Fatih
 * Sinirli tampon (dairesel kuyruk).
 *   bos  semaforu : bos goz sayisi  -> 0 ise tampon DOLU, uretici bekler
 *   dolu semaforu : dolu goz sayisi -> 0 ise tampon BOS,  tuketici bekler
 *   kilit         : diziyi ayni anda tek thread degistirsin
 * Kilit alinip birakilirken deadlock.h'deki dl_* fonksiyonlari cagrilmali,
 * yoksa kilitlenme izleyicisi kimin neyi tuttugunu bilemez. */
#ifndef BUFFER_H
#define BUFFER_H

#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>

typedef struct {
    char            ad;         /* 'A', 'B' */
    int             no;         /* 0, 1 ... (deadlock modulunde kaynak numarasi) */
    int            *veri;
    int             kapasite;
    int             adet;       /* su an icindeki eleman sayisi */
    int             bas, son;
    sem_t           bos, dolu;
    pthread_mutex_t kilit;
} Tampon;

int  tampon_kur(Tampon *t, char ad, int kapasite);
void tampon_sok(Tampon *t);   /* yok et */

/* Normal kullanim. Basarida 0; program bitiyorsa (dur=1) -1 doner.
 * thr: cagiran thread'in numarasi (log ve deadlock icin). */
int tampon_ekle(Tampon *t, int deger, int thr, atomic_int *dur);
int tampon_al  (Tampon *t, int *deger, int thr, atomic_int *dur);

/* Deney 3 icin dusuk seviyeli kilit fonksiyonlari.
 * kilitle: dur=1 olursa beklemeyi birakip -1 doner (timedlock ile). */
int  tampon_kilitle(Tampon *t, int thr, atomic_int *dur);
void tampon_kilit_ac(Tampon *t, int thr);

#endif
