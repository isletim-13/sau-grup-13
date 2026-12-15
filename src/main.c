/* SORUMLU: Ramazan
 * Akis: config oku -> tamponlari kur -> log/olcum/deadlock baslat ->
 *       thread'leri baslat -> t saniye bekle -> dur=1 -> join -> ozet */
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "isci.h"
#include "log.h"
#include "metrics.h"
#include "deadlock.h"

int main(int argc, char *argv[])
{
    const char *dosya = "config.txt";
    int ayrinti = 1;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-q") == 0) ayrinti = 0;
        else dosya = argv[i];
    }

    static Ayarlar ayar;
    if (config_oku(dosya, &ayar) != 0)
        return 1;

    log_baslat(ayrinti);
    /* TODO: tamponlari kur, olcum_baslat, dl_baslat, dl_izleyiciyi_baslat,
     *       her thread icin Isci doldur ve pthread_create,
     *       sleep(calisma_suresi), dur=1, join, dl_izleyiciyi_durdur,
     *       olcum_rapor, tamponlari sok */
    return 0;
}
