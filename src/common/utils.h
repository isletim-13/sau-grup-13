/* SORUMLU: Ramazan
 * Her modulun kullandigi kucuk yardimci fonksiyonlar. */
#ifndef UTILS_H
#define UTILS_H

/* Satirdaki "//" yorumunu ve bosluklari siler. */
void satir_temizle(char *satir);

/* Cagiran thread'i verilen milisaniye kadar uyutur. */
void bekle_ms(int ms);

/* Program basindan beri gecen sure (ms). Log ve olcumler bunu kullanir. */
long simdi_ms(void);

#endif
