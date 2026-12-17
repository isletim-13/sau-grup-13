/* SORUMLU: Yunus */
#include <pthread.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "deadlock.h"
#include "log.h"
#include "metrics.h"
#include "common/utils.h"

#define ESIK_MS     300    /* 300 ms'den fazla bekleyeni bloke kabul ettim */
#define ISRAR_TUR   3      /* yanlış alarm olmasın diye aynı döngüyü 3 tur üst üste görmeyi bekliyorum */
#define MAX_SATIR   40
#define SATIR_BOY   512
#define KAYNAK_SAY  (MAX_TAMPON * 3)

/* İzleyici kendi kendine deadlock'a girmesin diye buffer mutex'lerinden ayrı bir kilit tuttum */
static pthread_mutex_t dl_kilit = PTHREAD_MUTEX_INITIALIZER;
static int  thread_say;
static int  tutan[MAX_TAMPON];              /* buffer mutex'i şu an hangi thread'de (boşsa -1) */
static int  bekledigi[MAX_THREAD];          /* thread şu an neyi bekliyor (beklemiyorsa -1) */
static long bekleme_bas[MAX_THREAD];        /* kaç ms'dir beklediğini hesaplamak için */
static int  rol_giris[MAX_THREAD], rol_cikis[MAX_THREAD];
static char ad_tablo[MAX_THREAD][AD_UZUNLUK];

/* Aynı deadlock'ı sürekli ekrana basmamak ve özet istatistiklerini tutmak için kullandığım değişkenler */
static int           tespit_adedi;
static int           en_fazla_bloke;
static int           en_cok_bekleyen[KAYNAK_SAY];
static unsigned long son_imza, bildirilen_imza;
static int           imza_tekrar;

static pthread_t izleyici;
static atomic_int izleyici_dur;
static int       izleyici_aralik;
static int       izleyici_calisiyor;

void dl_baslat(int thread_sayisi)
{
    pthread_mutex_lock(&dl_kilit);
    thread_say = thread_sayisi;
    for (int i = 0; i < MAX_TAMPON; i++)
        tutan[i] = -1;
    for (int i = 0; i < MAX_THREAD; i++) {
        bekledigi[i] = -1;
        rol_giris[i] = rol_cikis[i] = -1;
        ad_tablo[i][0] = '\0';
    }
    memset(en_cok_bekleyen, 0, sizeof(en_cok_bekleyen));
    tespit_adedi = en_fazla_bloke = imza_tekrar = 0;
    son_imza = bildirilen_imza = 0;
    pthread_mutex_unlock(&dl_kilit);
}

void dl_rol_tanimla(int thr, const char *ad, int giris, int cikis)
{
    pthread_mutex_lock(&dl_kilit);
    strncpy(ad_tablo[thr], ad, AD_UZUNLUK - 1);
    ad_tablo[thr][AD_UZUNLUK - 1] = '\0';
    rol_giris[thr] = giris;
    rol_cikis[thr] = cikis;
    pthread_mutex_unlock(&dl_kilit);
}

void dl_istiyor(int thr, int kaynak)
{
    pthread_mutex_lock(&dl_kilit);
    bekledigi[thr] = kaynak;
    bekleme_bas[thr] = simdi_ms();
    pthread_mutex_unlock(&dl_kilit);
}

void dl_aldi(int thr, int kaynak)
{
    pthread_mutex_lock(&dl_kilit);
    bekledigi[thr] = -1;
    if (kaynak % 3 == 0)                    /* alınan kaynak mutex ise sahibini kaydettim */
        tutan[kaynak / 3] = thr;
    pthread_mutex_unlock(&dl_kilit);
}

void dl_birakti(int thr, int kaynak)
{
    pthread_mutex_lock(&dl_kilit);
    if (kaynak % 3 == 0 && tutan[kaynak / 3] == thr)
        tutan[kaynak / 3] = -1;
    pthread_mutex_unlock(&dl_kilit);
}

/* Buradaki yardımcıları dl_kilit zaten kilitliyken çağırıyorum */

static void kaynak_adi(char *cikti, size_t boy, int k)
{
    char harf = (char)('A' + k / 3);
    switch (k % 3) {
    case 0:  snprintf(cikti, boy, "%c tamponunun kilidi", harf); break;
    case 1:  snprintf(cikti, boy, "%c tamponunda yer (tampon dolu)", harf); break;
    default: snprintf(cikti, boy, "%c tamponunda veri (tampon boş)", harf); break;
    }
}

/* Bekleyen bir thread'i kimlerin kurtarabileceğini bulmak için yazdım (kilit boşsa -1 döner) */
static int serbest_birakabilecekler(int i, int *cikti)
{
    int k = bekledigi[i], n = k / 3, adet = 0;

    if (k % 3 == 0) {                       /* mutex bekliyorsa sadece kilidi tutan thread açabilir */
        if (tutan[n] < 0 || tutan[n] == i)
            return -1;
        cikti[adet++] = tutan[n];
        return adet;
    }
    for (int j = 0; j < thread_say; j++) {
        if (j == i)
            continue;
        if (k % 3 == 1 && rol_giris[j] == n)    /* boş yer bekliyorsa o buffer'ı tüketenler yer açabilir */
            cikti[adet++] = j;
        if (k % 3 == 2 && rol_cikis[j] == n)    /* veri bekliyorsa o buffer'a üretenler veri koyabilir */
            cikti[adet++] = j;
    }
    return adet;
}

static void satira_ekle(char *satir, const char *bicim, ...)
{
    size_t kullanilan = strlen(satir);
    va_list arg;
    va_start(arg, bicim);
    vsnprintf(satir + kullanilan, SATIR_BOY - kullanilan, bicim, arg);
    va_end(arg);
}

/* Periyodik olarak bloke thread'leri tarayıp deadlock var mı baktığım ana fonksiyon */
static void tara(void)
{
    static char satir[MAX_SATIR][SATIR_BOY];    /* stack şişmesin diye static yaptım, zaten tek izleyici thread giriyor */
    int satir_say = 0, bildir = 0;
    int engelli[MAX_THREAD], serbest[MAX_THREAD];
    int bekleyen[KAYNAK_SAY];

    pthread_mutex_lock(&dl_kilit);
    long simdi = simdi_ms();
    memset(bekleyen, 0, sizeof(bekleyen));

    /* Önce eşik süresini aşanları bloke olarak işaretleyip kaynak bazlı bekleyenleri sayıyorum */
    int bloke_say = 0;
    for (int i = 0; i < thread_say; i++) {
        engelli[i] = bekledigi[i] >= 0 && simdi - bekleme_bas[i] >= ESIK_MS;
        serbest[i] = !engelli[i];
        if (engelli[i]) {
            bloke_say++;
            bekleyen[bekledigi[i]]++;
        }
    }
    if (bloke_say > en_fazla_bloke)
        en_fazla_bloke = bloke_say;
    for (int k = 0; k < KAYNAK_SAY; k++)
        if (bekleyen[k] > en_cok_bekleyen[k])
            en_cok_bekleyen[k] = bekleyen[k];

    /* Bloke olmayan bir thread'in kurtarabileceği thread'leri sırayla eliyorum */
    int degisti = 1;
    while (degisti) {
        degisti = 0;
        for (int i = 0; i < thread_say; i++) {
            if (serbest[i])
                continue;
            int aday[MAX_THREAD];
            int adet = serbest_birakabilecekler(i, aday);
            int kurtuldu = (adet < 0);
            for (int a = 0; a < adet && !kurtuldu; a++)
                if (serbest[aday[a]])
                    kurtuldu = 1;
            if (kurtuldu) {
                serbest[i] = 1;
                degisti = 1;
            }
        }
    }

    /* Elemeden sonra hala kurtulamayan kalmadıysa deadlock yoktur */
    int ilk = -1, kalan_say = 0;
    for (int i = 0; i < thread_say; i++)
        if (!serbest[i]) {
            kalan_say++;
            if (ilk < 0)
                ilk = i;
        }
    if (kalan_say == 0) {
        son_imza = 0;
        imza_tekrar = 0;
        pthread_mutex_unlock(&dl_kilit);
        return;
    }

    /* Kalanlar arasında kim kimi bekliyor takip edip döngüyü yakalıyorum */
    int yol[MAX_THREAD], konum[MAX_THREAD], yol_uz = 0, dongu_bas = -1;
    for (int i = 0; i < thread_say; i++)
        konum[i] = -1;
    for (int cur = ilk; cur >= 0;) {
        konum[cur] = yol_uz;
        yol[yol_uz++] = cur;
        int aday[MAX_THREAD];
        int adet = serbest_birakabilecekler(cur, aday);
        int sonraki = (adet > 0) ? aday[0] : -1;
        if (sonraki >= 0 && konum[sonraki] >= 0) {
            dongu_bas = konum[sonraki];
            break;
        }
        cur = sonraki;
    }
    int dongu_uz = (dongu_bas >= 0) ? yol_uz - dongu_bas : 0;

    /* Aynı deadlock tekrar tekrar mı görülüyor anlamak için basit bir hash çıkardım */
    unsigned long imza = 7;
    int imza_say = dongu_uz > 0 ? dongu_uz : kalan_say;
    for (int s = 0; s < imza_say; s++) {
        int i = dongu_uz > 0 ? yol[dongu_bas + s] : s;
        if (dongu_uz == 0 && serbest[i])
            continue;
        imza += (unsigned long)(i + 1) * 1000003UL ^ (unsigned long)(bekledigi[i] + 1) * 7919UL ^
                (unsigned long)bekleme_bas[i] * 31UL;
    }
    if (imza == son_imza)
        imza_tekrar++;
    else {
        son_imza = imza;
        imza_tekrar = 1;
    }

    if (imza_tekrar >= ISRAR_TUR && imza != bildirilen_imza) {
        bildirilen_imza = imza;
        tespit_adedi++;
        bildir = 1;

        /* Log basarken dl_kilit'i tutmayayım diye mesajları önce diziye doldurup kilidi bıraktıktan sonra yazdırıyorum */
        satir[0][0] = '\0';
        satira_ekle(satir[0], "KİLİTLENME TESPİT EDİLDİ: ");
        if (dongu_uz > 0) {
            for (int s = 0; s < dongu_uz; s++)
                satira_ekle(satir[0], "%s → ", ad_tablo[yol[dongu_bas + s]]);
            satira_ekle(satir[0], "%s", ad_tablo[yol[dongu_bas]]);
        } else {
            satira_ekle(satir[0], "(döngü yok, bırakacak kimse kalmamış thread'ler var)");
        }
        satir_say = 1;

        int say = dongu_uz > 0 ? dongu_uz : 0;
        for (int s = 0; s < say && satir_say < MAX_SATIR - 6; s++) {
            int i = yol[dongu_bas + s];
            char kaynak[80];
            kaynak_adi(kaynak, sizeof(kaynak), bekledigi[i]);
            satir[satir_say][0] = '\0';
            satira_ekle(satir[satir_say], "  %s bekliyor: %s", ad_tablo[i], kaynak);
            int tutuyor = 0;
            for (int n = 0; n < MAX_TAMPON; n++)
                if (tutan[n] == i) {
                    satira_ekle(satir[satir_say], tutuyor ? ", %c" : "; elinde: %c", 'A' + n);
                    tutuyor = 1;
                }
            if (tutuyor)
                satira_ekle(satir[satir_say], " kilidi");
            satir_say++;
        }

        satir[satir_say][0] = '\0';
        satira_ekle(satir[satir_say], "  Bloke thread sayısı: %d (", kalan_say);
        int yazilan = 0;
        for (int i = 0; i < thread_say; i++)
            if (!serbest[i])
                satira_ekle(satir[satir_say], yazilan++ ? ", %s" : "%s", ad_tablo[i]);
        satira_ekle(satir[satir_say], ")");
        satir_say++;

        for (int k = 0; k < KAYNAK_SAY && satir_say < MAX_SATIR; k++)
            if (bekleyen[k] >= 2) {
                char kaynak[80];
                kaynak_adi(kaynak, sizeof(kaynak), k);
                snprintf(satir[satir_say++], SATIR_BOY,
                         "  Kaynak çekişmesi: %s için %d thread bekliyor", kaynak, bekleyen[k]);
            }
    }
    pthread_mutex_unlock(&dl_kilit);

    if (bildir) {
        olcum_kilitlenme();
        for (int s = 0; s < satir_say; s++)
            log_yaz("%s", satir[s]);
    }
}

static void *izleyici_calis(void *arg)
{
    (void)arg;
    while (!atomic_load(&izleyici_dur)) {
        bekle_ms(izleyici_aralik);
        tara();
    }
    return NULL;
}

void dl_izleyiciyi_baslat(int aralik_ms)
{
    izleyici_aralik = aralik_ms;
    atomic_store(&izleyici_dur, 0);
    if (pthread_create(&izleyici, NULL, izleyici_calis, NULL) == 0)
        izleyici_calisiyor = 1;
}

void dl_izleyiciyi_durdur(void)
{
    if (!izleyici_calisiyor)
        return;
    atomic_store(&izleyici_dur, 1);
    pthread_join(izleyici, NULL);
    izleyici_calisiyor = 0;
}

int dl_tespit_sayisi(void)
{
    pthread_mutex_lock(&dl_kilit);
    int s = tespit_adedi;
    pthread_mutex_unlock(&dl_kilit);
    return s;
}

void dl_ozet_yaz(void)
{
    pthread_mutex_lock(&dl_kilit);
    int en_cok = 0, en_cok_k = -1;
    for (int k = 0; k < KAYNAK_SAY; k++)
        if (en_cok_bekleyen[k] > en_cok) {
            en_cok = en_cok_bekleyen[k];
            en_cok_k = k;
        }
    int tespit = tespit_adedi, bloke = en_fazla_bloke;
    pthread_mutex_unlock(&dl_kilit);

    printf("\n--- KİLİTLENME / ÇEKİŞME ÖZETİ ---\n");
    printf("Kilitlenme tespit sayısı           : %d\n", tespit);
    printf("Aynı anda en çok bloke thread      : %d (eşik: %d ms)\n", bloke, ESIK_MS);
    if (en_cok_k >= 0) {
        char kaynak[80];
        kaynak_adi(kaynak, sizeof(kaynak), en_cok_k);
        printf("En çok çekişilen kaynak            : %s (%d thread bekledi)\n", kaynak, en_cok);
    } else {
        printf("En çok çekişilen kaynak            : yok (uzun süre bekleyen olmadı)\n");
    }
}
