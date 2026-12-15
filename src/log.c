/* SORUMLU: Yunus */
#include "log.h"

void log_baslat(int ayrinti)
{
    (void)ayrinti;
    /* TODO */
}

void log_yaz(const char *bicim, ...)
{
    (void)bicim;
    /* TODO: mutex al -> "[  123 ms] " + vprintf -> mutex birak */
}

void log_kilit(const char *kim, char tampon, int aldi_mi)
{
    (void)kim; (void)tampon; (void)aldi_mi;
    /* TODO: "P1, A kilidini aldi" / "... birakti" */
}
