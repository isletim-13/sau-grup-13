/* SORUMLU: Fatih
 * Üretici, her sure_ms de bir tamsayı üret ve çıkış tamponuna koyar.. */
#include <stdatomic.h>
#include "isci.h"
#include "log.h"
#include "metrics.h"
#include "common/utils.h"

/* Bütün üreticilerin ortak sayacı, üretilen sayı benzersiz */
static atomic_int sonraki_sayi = 1;

void *uretici_calis(void *arg)
{
    Isci *w = arg;
    const ThreadAyar *a = w->ayar;
    Tampon *cikis = &w->tamponlar[a->cikis];

    while (!atomic_load(w->dur)) {
        bekle_ms(a->sure_ms);                       /* üretme aralığı */
        int sayi = atomic_fetch_add(&sonraki_sayi, 1);
        if (tampon_ekle(cikis, sayi, w->no, a->ad, w->dur) != 0)
            break;                                  /* program bitiyor */
        olcum_uretti(w->no);
        log_olay("%s, %c tamponuna %d üretti", a->ad, cikis->ad, sayi);
    }
    return NULL;
}
