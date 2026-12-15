/* SORUMLU: Ramazan */
#include <stdio.h>
#include "config.h"
#include "common/utils.h"

int config_oku(const char *dosya, Ayarlar *ayar)
{
    (void)ayar;
    /* TODO: satir satir oku; A[22], t:20, P1>A, A>C1, B>C3>A, P1:2, kilit:ters */
    fprintf(stderr, "config_oku henuz yazilmadi (%s)\n", dosya);
    return -1;
}

void config_yazdir(const Ayarlar *ayar)
{
    (void)ayar;
    /* TODO: okunan ayarlari ekrana bas */
}
