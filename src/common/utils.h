/* SORUMLU: Ramazan
 * Modüllerin kullandiği küçük yardımcı fonksiyonları burada topladım. */
#ifndef UTILS_H
#define UTILS_H

/* Satırdaki "//" yorumunu ve tüm boşlukları siliyoruz */
void satir_temizle(char *satir);

/* Bu fonksiyonun cagrıldıgı yerde milisaniye süresi kadar bekletiyoruz */
void bekle_ms(int ms);

/* Programın ilk zaman sorgusundan bu yana geçen süre. Log ve ölçümler kullanılır. */
long      simdi_ms(void);
long long simdi_us(void);

#endif
