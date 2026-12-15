/* SORUMLU: Ramazan
 * Yapilandirma dosyasini (config.txt) okur. */
#ifndef CONFIG_H
#define CONFIG_H

#define MAX_TAMPON  26      /* tampon adlari A..Z */
#define MAX_THREAD  64
#define AD_UZUNLUK  8
#define TAMPON_YOK  (-1)

typedef struct {
    char ad[AD_UZUNLUK];    /* "P1", "C3" ... */
    int  giris;             /* tukettigi tampon (0=A, 1=B), uretici icin TAMPON_YOK */
    int  cikis;             /* urettigi tampon, sadece tuketen icin TAMPON_YOK */
    int  sure_ms;           /* uretme araligi / tuketme suresi */
} ThreadAyar;

typedef struct {
    int        tampon_boyutu[MAX_TAMPON];  /* 0 = bu tampon yok */
    int        calisma_suresi;             /* t: degeri, saniye */
    int        ters_kilit;                 /* "kilit:ters" satiri varsa 1 (Deney 3) */
    ThreadAyar thread[MAX_THREAD];
    int        thread_sayisi;
} Ayarlar;

/* Basarida 0, hatada -1 doner ve hatanin satirini ekrana yazar. */
int  config_oku(const char *dosya, Ayarlar *ayar);
void config_yazdir(const Ayarlar *ayar);

#endif
