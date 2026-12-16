/* SORUMLU: Ramazan
 * Yapılandırma */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "common/utils.h"

/* "A"-"Z" arası tek harfi 0-25 indeksine çeviriyorum, değilse TAMPON_YOK döndürüyorum */
static int tampon_indeksi(const char *s)
{
    if (s[0] >= 'A' && s[0] <= 'Z' && s[1] == '\0')
        return s[0] - 'A';
    return TAMPON_YOK;
}

/* "P1", "C12" gibi geçerli bir iş parçacığı adı mı diye kontrol ediyorum (ilk harf tür, gerisi rakam) */
static int ad_gecerli(const char *s, char tur)
{
    size_t n = strlen(s);
    if (s[0] != tur || n < 2 || n >= AD_UZUNLUK)
        return 0;
    for (size_t i = 1; i < n; i++)
        if (!isdigit((unsigned char)s[i]))
            return 0;
    return 1;
}

/* Pozitif tam sayıyı çeviriyorum, geçersiz bir değerse -1 döndürüyorum */
static int sayi_oku(const char *s, int *sonuc)
{
    char *son;
    long v = strtol(s, &son, 10);
    if (*s == '\0' || *son != '\0' || v <= 0 || v > 1000000)
        return -1;
    *sonuc = (int)v;
    return 0;
}

/* İsmi verilen iş parçacığını listede arıyorum, yoksa yeni ekliyorum. Yer kalmadıysa NULL döndürüyorum. */
static ThreadAyar *thread_bul_veya_ekle(Ayarlar *a, const char *ad)
{
    for (int i = 0; i < a->thread_sayisi; i++)
        if (strcmp(a->thread[i].ad, ad) == 0)
            return &a->thread[i];

    if (a->thread_sayisi >= MAX_THREAD)
        return NULL;

    ThreadAyar *t = &a->thread[a->thread_sayisi++];
    strcpy(t->ad, ad);               /* Uzunluğunu zaten ad_gecerli içinde kontrol ettim */
    t->giris = TAMPON_YOK;
    t->cikis = TAMPON_YOK;
    t->sure_ms = 0;
    return t;
}

/* Temizlenmiş tek bir satırı ayrıştırıyorum. Hatalı bir biçimse -1 döndürüyorum. */
static int satir_isle(Ayarlar *a, char *s)
{
    int sayi;
    ThreadAyar *t;

    if (strcmp(s, "kilit:ters") == 0) {
        a->ters_kilit = 1;
        return 0;
    }

    /* A[22] biçimindeyse tampon boyutunu alıyorum */
    if (s[0] >= 'A' && s[0] <= 'Z' && s[1] == '[') {
        size_t n = strlen(s);
        if (s[n - 1] != ']')
            return -1;
        s[n - 1] = '\0';
        if (sayi_oku(s + 2, &sayi) != 0)
            return -1;
        a->tampon_boyutu[s[0] - 'A'] = sayi;
        return 0;
    }

    /* t:20, P1:2 veya C1:2 gibi süre tanımlarını burada okuyorum */
    char *iki_nokta = strchr(s, ':');
    if (iki_nokta != NULL) {
        *iki_nokta = '\0';
        const char *anahtar = s, *deger = iki_nokta + 1;
        if (sayi_oku(deger, &sayi) != 0)
            return -1;
        if (strcmp(anahtar, "t") == 0) {
            a->calisma_suresi = sayi;
            return 0;
        }
        if (ad_gecerli(anahtar, 'P') || ad_gecerli(anahtar, 'C')) {
            if ((t = thread_bul_veya_ekle(a, anahtar)) == NULL)
                return -1;
            t->sure_ms = sayi;
            return 0;
        }
        return -1;
    }

    /* '>' işaretiyle ayrılmış bağlantıları (P1>A, A>C1, B>C3>A gibi) parçalara ayırıyorum */
    char *parca[3];
    int adet = 0;
    char *kalan = s;
    while (adet < 3) {
        parca[adet++] = kalan;
        char *ok = strchr(kalan, '>');
        if (ok == NULL) { kalan = NULL; break; }
        *ok = '\0';
        kalan = ok + 1;
    }
    if (kalan != NULL)
        return -1;                      /* 3'ten fazla parça varsa hatalı sayıyorum */

    if (adet == 2 && ad_gecerli(parca[0], 'P') && tampon_indeksi(parca[1]) >= 0) {
        /* üretici */
        if ((t = thread_bul_veya_ekle(a, parca[0])) == NULL || t->cikis != TAMPON_YOK)
            return -1;
        t->cikis = tampon_indeksi(parca[1]);
        return 0;
    }
    if (adet == 2 && tampon_indeksi(parca[0]) >= 0 && ad_gecerli(parca[1], 'C')) {
        /* tüketici */
        if ((t = thread_bul_veya_ekle(a, parca[1])) == NULL || t->giris != TAMPON_YOK)
            return -1;
        t->giris = tampon_indeksi(parca[0]);
        return 0;
    }
    if (adet == 3 && tampon_indeksi(parca[0]) >= 0 && ad_gecerli(parca[1], 'C') &&
        tampon_indeksi(parca[2]) >= 0) {
        /* hem tüketen hem üreten tüketici */
        if ((t = thread_bul_veya_ekle(a, parca[1])) == NULL || t->giris != TAMPON_YOK)
            return -1;
        t->giris = tampon_indeksi(parca[0]);
        t->cikis = tampon_indeksi(parca[2]);
        return 0;
    }
    return -1;
}

/* Dosyayı bitirdikten sonra eksik veya hatalı bir ayar kalmış mı diye kontrol ediyorum. */
static int config_dogrula(const Ayarlar *a)
{
    if (a->calisma_suresi <= 0) {
        fprintf(stderr, "Hata: çalışma süresi (t:) tanımlı değil\n");
        return -1;
    }
    if (a->thread_sayisi < 3) {
        fprintf(stderr, "Hata: en az 3 iş parçacığı gerekli\n");
        return -1;
    }
    for (int i = 0; i < a->thread_sayisi; i++) {
        const ThreadAyar *t = &a->thread[i];
        if (t->sure_ms <= 0) {
            fprintf(stderr, "Hata: %s için süre tanımlı değil\n", t->ad);
            return -1;
        }
        if (t->giris == TAMPON_YOK && t->cikis == TAMPON_YOK) {
            fprintf(stderr, "Hata: %s hiçbir tampona bağlı değil\n", t->ad);
            return -1;
        }
        if ((t->giris != TAMPON_YOK && a->tampon_boyutu[t->giris] == 0) ||
            (t->cikis != TAMPON_YOK && a->tampon_boyutu[t->cikis] == 0)) {
            fprintf(stderr, "Hata: %s boyutu tanımlanmamış bir tampon kullanıyor\n", t->ad);
            return -1;
        }
    }
    return 0;
}

int config_oku(const char *dosya, Ayarlar *ayar)
{
    FILE *f = fopen(dosya, "r");
    if (f == NULL) {
        perror(dosya);
        return -1;
    }

    memset(ayar, 0, sizeof(*ayar));
    char satir[256];
    int no = 0, sonuc = 0;

    while (fgets(satir, sizeof(satir), f) != NULL) {
        no++;
        satir_temizle(satir);
        if (satir[0] == '\0')
            continue;                    /* Boş ya da sadece yorum olan satırları atlıyorum */
        char kopya[256];
        strcpy(kopya, satir);            /* satir_isle metni parçalayacağı için hata mesajında göstermek üzere orijinalini saklıyorum */
        if (satir_isle(ayar, satir) != 0) {
            fprintf(stderr, "Hata: %s, %d. satır geçersiz: %s\n", dosya, no, kopya);
            sonuc = -1;
            break;
        }
    }
    fclose(f);
    return sonuc == 0 ? config_dogrula(ayar) : -1;
}

void config_yazdir(const Ayarlar *a)
{
    printf("Çalışma süresi: %d sn, ters kilit modu: %s\n", a->calisma_suresi,
           a->ters_kilit ? "açık" : "kapalı");
    for (int i = 0; i < MAX_TAMPON; i++)
        if (a->tampon_boyutu[i] > 0)
            printf("Tampon %c: boyut %d\n", 'A' + i, a->tampon_boyutu[i]);
    for (int i = 0; i < a->thread_sayisi; i++) {
        const ThreadAyar *t = &a->thread[i];
        printf("%s: giriş=%c çıkış=%c süre=%d ms\n", t->ad,
               t->giris == TAMPON_YOK ? '-' : 'A' + t->giris,
               t->cikis == TAMPON_YOK ? '-' : 'A' + t->cikis, t->sure_ms);
    }
}
