/* SORUMLU: Yunus
 * Ekrana zaman damgalı log basma fonksiyonları.
 * Seviye 2'de her şey açık, 1'de (-q) kilit logları kapalı, 0'da (-s) sadece ana mesajlar ve deadlock basılır. */
#ifndef LOG_H
#define LOG_H

void log_baslat(int seviye);

/* Seviyeden bağımsız her durumda basılacak mesajlar için */
void log_yaz(const char *bicim, ...) __attribute__((format(printf, 1, 2)));

/* Üretim ve tüketim logları için kullandım (-s modunda gizlenir) */
void log_olay(const char *bicim, ...) __attribute__((format(printf, 1, 2)));

/* Kilit alma/bırakma satırları çok kalabalık yaptığı için ayrı fonksiyona ayırdım */
void log_kilit(const char *kim, char tampon, int aldi_mi);

#endif
