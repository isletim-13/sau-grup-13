/* SORUMLU: Fatih
 dairesel kuyruk mantigiyla sinirli tampon 
   bos  , bos yer sayisi 
   dolu ,dolu yer sayisi 
   kilit , ayni anda tek thread islem yapsin diye
   not: deadlock olmamasi icin once semaforu sonra mutexi  */
#ifndef BUFFER_H
#define BUFFER_H

#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>

typedef struct {
    char            ad;         /* tampon adi A B ... */
    int             no;         /* 0, 1 ... deadlock  kaynak */
    int            *veri;
    int             kapasite;
    int             adet;       /* şu an içindeki eleman sayısı */
    int             bas, son;
    sem_t           bos, dolu;
    pthread_mutex_t kilit;
} Tampon;

int  tampon_kur(Tampon *t, char ad, int kapasite);
void tampon_sok(Tampon *t);

/* Normal kullanım. Başarıda 0,, program bitiyorsa *dur == 1 -1 döner.
 * thr: çağıran threadin numara, kim log icin */
int tampon_ekle(Tampon *t, int deger, int thr, const char *kim, atomic_int *dur);
int tampon_al  (Tampon *t, int *deger, int thr, const char *kim, atomic_int *dur);

/* Düşük seviyeli parça Deney 3 kilit */
int  tampon_yer_bekle (Tampon *t, int thr, atomic_int *dur);   /* bostan 1 al */
int  tampon_veri_bekle(Tampon *t, int thr, atomic_int *dur);   /* doludan 1 al */
void tampon_yer_ver   (Tampon *t);                             /* bosu 1 artır */
void tampon_veri_ver  (Tampon *t);                             /* doluyu 1 artır */
int  tampon_kilitle   (Tampon *t, int thr, const char *kim, atomic_int *dur);
void tampon_kilit_ac  (Tampon *t, int thr, const char *kim);
void tampon_yaz_kilitli(Tampon *t, int deger);                 /* kilit elde olmalı */
int  tampon_oku_kilitli(Tampon *t);                            /* // */

#endif
