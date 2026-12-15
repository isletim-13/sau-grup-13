/* SORUMLU: Fatih */
#include "isci.h"
#include "log.h"
#include "metrics.h"

void *uretici_calis(void *arg)
{
    Isci *w = arg;
    (void)w;
    /* TODO: dur=0 iken: bekle_ms(sure) -> sayi uret -> tampon_ekle -> log + olcum */
    return NULL;
}
