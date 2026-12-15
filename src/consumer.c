/* SORUMLU: Fatih */
#include "isci.h"
#include "log.h"
#include "metrics.h"

void *tuketici_calis(void *arg)
{
    Isci *w = arg;
    (void)w;
    /* TODO: tampon_al -> log -> bekle_ms(sure) -> cikis varsa tampon_ekle
     * ters_kilit=1 ve giris+cikis varsa: girisi kilitle, kilidi TUTARKEN
     * cikisi kilitle (A->B ve B->A tuketicileri zit sirada kilitler) */
    return NULL;
}
