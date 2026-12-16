/* SORUMLU: Ramazan
 * Akış: config oku -> tamponları kur -> log/ölçüm/izleyici başlat ->
 *       thread'leri başlat -> t saniye bekle -> dur=1 -> join -> özet
 * Kullanım: ./simulasyon [config.txt] [-q | -s]
 *   -q : kilit alma/bırakma satırlarını yazma
 *   -s : kilit ve üretim/tüketim satırlarını yazma (sadece özet ve kilitlenme) */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "buffer.h"
#include "config.h"
#include "deadlock.h"
#include "isci.h"
#include "log.h"
#include "metrics.h"

int main(int argc, char *argv[])
{
    const char *dosya = "config.txt";
    int seviye = 2;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-q") == 0)
            seviye = 1;
        else if (strcmp(argv[i], "-s") == 0)
            seviye = 0;
        else
            dosya = argv[i];
    }

    static Ayarlar ayar;
    if (config_oku(dosya, &ayar) != 0)
        return 1;

    log_baslat(seviye);
    config_yazdir(&ayar);

    /* Boyutu verilen her tampon için bir Tampon oluştur */
    static Tampon tamponlar[MAX_TAMPON];
    for (int i = 0; i < MAX_TAMPON; i++)
        if (ayar.tampon_boyutu[i] > 0 &&
            tampon_kur(&tamponlar[i], (char)('A' + i), ayar.tampon_boyutu[i]) != 0) {
            fprintf(stderr, "Hata: %c tamponu için bellek ayrılamadı\n", 'A' + i);
            return 1;
        }

    olcum_baslat(ayar.thread_sayisi);
    dl_baslat(ayar.thread_sayisi);

    static Isci isciler[MAX_THREAD];
    static pthread_t idler[MAX_THREAD];
    atomic_int dur = 0;

    for (int i = 0; i < ayar.thread_sayisi; i++) {
        const ThreadAyar *t = &ayar.thread[i];
        isciler[i].no = i;
        isciler[i].ayar = t;
        isciler[i].tamponlar = tamponlar;
        isciler[i].ters_kilit = ayar.ters_kilit;
        isciler[i].dur = &dur;
        olcum_adlandir(i, t->ad);
        dl_rol_tanimla(i, t->ad, t->giris, t->cikis);
    }

    log_yaz("Simülasyon başlıyor (%d sn, %d thread)", ayar.calisma_suresi, ayar.thread_sayisi);
    dl_izleyiciyi_baslat(100);
    for (int i = 0; i < ayar.thread_sayisi; i++) {
        void *(*govde)(void *) = (ayar.thread[i].giris == TAMPON_YOK) ? uretici_calis
                                                                      : tuketici_calis;
        if (pthread_create(&idler[i], NULL, govde, &isciler[i]) != 0) {
            fprintf(stderr, "Hata: %s başlatılamadı\n", ayar.thread[i].ad);
            return 1;
        }
    }

    sleep((unsigned)ayar.calisma_suresi);           /* ana thread sadece bekler */
    atomic_store(&dur, 1);                          /* herkese "bitir" de */

    for (int i = 0; i < ayar.thread_sayisi; i++)
        pthread_join(idler[i], NULL);
    dl_izleyiciyi_durdur();
    log_yaz("Simülasyon bitti");

    /* Veri bütünlüğü: üretilen = tüketilen + tamponlarda kalan olmalı */
    long kalan = 0;
    for (int i = 0; i < MAX_TAMPON; i++)
        if (ayar.tampon_boyutu[i] > 0) {
            kalan += tamponlar[i].adet;
            tampon_sok(&tamponlar[i]);
        }
    printf("\nTamponlarda kalan öğe: %ld\n", kalan);

    olcum_rapor(ayar.calisma_suresi);
    dl_ozet_yaz();
    return 0;
}
