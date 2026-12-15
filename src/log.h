/* SORUMLU: Yunus
 * Zaman damgali log. Birden fazla thread ayni anda yazsa da
 * satirlar karismasin diye kendi mutex'i olmali. */
#ifndef LOG_H
#define LOG_H

/* ayrinti=0 ise "kilidi aldi/birakti" satirlari basilmaz (-q secenegi) */
void log_baslat(int ayrinti);
void log_yaz(const char *bicim, ...);
void log_kilit(const char *kim, char tampon, int aldi_mi);

#endif
