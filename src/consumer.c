/* SORUMLU: Fatih
 * Tüketici tampondan alır, sure_ms hesapla. Çıkış tamponu tanımlıysa
 * B>C3>A sonucu koy. */
#include "isci.h"
#include "log.h"
#include "metrics.h"
#include "common/utils.h"

/* Normal mod, kilitler her zaman kısa süreli ve tek tek alınır */
static void normal_mod(Isci *w)
{
    const ThreadAyar *a = w->ayar;
    Tampon *giris = &w->tamponlar[a->giris];

    while (!atomic_load(w->dur)) {
        int sayi;
        if (tampon_al(giris, &sayi, w->no, a->ad, w->dur) != 0)
            break;
        olcum_tuketti(w->no);
        log_olay("%s, %c tamponundan %d tüketti", a->ad, giris->ad, sayi);

        bekle_ms(a->sure_ms);                       /* hesaplamayı simüle et */

        if (a->cikis != TAMPON_YOK) {
            Tampon *cikis = &w->tamponlar[a->cikis];
            if (tampon_ekle(cikis, sayi, w->no, a->ad, w->dur) != 0)
                break;
            olcum_uretti(w->no);
            log_olay("%s, %c tamponuna %d üretti", a->ad, cikis->ad, sayi);
        }
    }
}

/* Deney 3 modu, hem tüketen hem üreten thread giriş kilidini tuturken çıkış
 * kilidi isterr. A>C1>B ile B>C3>A zıt sırada kilitlediği için birbirlerini
 * bekliyor. döngüsel bekleme yani kilitlenme. */
static void ters_mod(Isci *w)
{
    const ThreadAyar *a = w->ayar;
    Tampon *giris = &w->tamponlar[a->giris];
    Tampon *cikis = &w->tamponlar[a->cikis];

    while (!atomic_load(w->dur)) {
        /* Semaforlar kilitlerden önce alınır, veri var?, çıkışta yer var? */
        if (tampon_veri_bekle(giris, w->no, w->dur) != 0) break;
        if (tampon_yer_bekle(cikis, w->no, w->dur) != 0) break;

        if (tampon_kilitle(giris, w->no, a->ad, w->dur) != 0) break;
        int sayi = tampon_oku_kilitli(giris);
        olcum_tuketti(w->no);
        log_olay("%s, %c tamponundan %d tüketti", a->ad, giris->ad, sayi);

        bekle_ms(1);        /* zıt sırada kilitleyen threade araya girme fırsatı */

        /* Giriş kilidi var, şimdi çıkış kilidi */
        if (tampon_kilitle(cikis, w->no, a->ad, w->dur) != 0) {
            /* Program bitiyor ve çıkış kilidi alınamadı. elimizdeki giriş kilidini
             * bırak, yoksa main kilitli bir mutexi yok edeer. */
            tampon_kilit_ac(giris, w->no, a->ad);
            break;
        }
        tampon_yaz_kilitli(cikis, sayi);
        olcum_uretti(w->no);
        log_olay("%s, %c tamponuna %d üretti", a->ad, cikis->ad, sayi);

        tampon_kilit_ac(cikis, w->no, a->ad);
        tampon_kilit_ac(giris, w->no, a->ad);
        tampon_yer_ver(giris);
        tampon_veri_ver(cikis);

        bekle_ms(a->sure_ms);                       /* hesaplamayı simüle edyor */
    }
}

void *tuketici_calis(void *arg)
{
    Isci *w = arg;
    const ThreadAyar *a = w->ayar;

    if (w->ters_kilit && a->giris != TAMPON_YOK && a->cikis != TAMPON_YOK)
        ters_mod(w);
    else
        normal_mod(w);
    return NULL;
}
