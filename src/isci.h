/* SORUMLU: Fatih
 * Üretici ve tüketici threadlerinin ortak bilgi paketi. */
#ifndef ISCI_H
#define ISCI_H

#include <stdatomic.h>
#include "buffer.h"
#include "config.h"

typedef struct {
    int               no;          /* 0  thread_sayisi-1 */
    const ThreadAyar *ayar;
    Tampon           *tamponlar;   /*  elemanlı dizi A=0, B=1 ... */
    int               ters_kilit;  /* Deney 3 modu */
    atomic_int       *dur;         /* 1 olunca thread döngüden çıkar */
} Isci;

void *uretici_calis(void *arg);   /* producer.c */
void *tuketici_calis(void *arg);  /* consumer.c */

#endif
