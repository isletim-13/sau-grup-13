/* SORUMLU: Ramazan
 * Her modülün kullandığı küçük yardımcı fonksiyonlar. */
#ifndef UTILS_H
#define UTILS_H

/* Satırdaki "//" yorumunu ve tüm boşlukları (\r dahil) siler. */
void satir_temizle(char *satir);

/* Çağıran iş parçacığını verilen milisaniye kadar uyutur. */
void bekle_ms(int ms);

/* Programın ilk zaman sorgusundan bu yana geçen süre. Log ve ölçümler kullanır. */
long      simdi_ms(void);
long long simdi_us(void);

#endif
