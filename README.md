# İşletim Sistemleri Dönem Projesi

Üretici-tüketici sistemi, sınırlı tampon, kilitlenme tespiti ve performans ölçümü.

## Derleme ve çalıştırma

    make
    ./simulasyon config.txt             # tüm loglar
    ./simulasyon config.txt -q          # kilit satırları olmadan
    ./simulasyon deneyler/deney1.txt -s # sadece özet ve kilitlenme mesajları

Deney çıktısını dosyaya almak için:

    ./simulasyon deneyler/deney3.txt -q > cikti_deney3.txt

## Dosyalar

- `src/main.c`, `src/config.c`, `src/common/utils.c`: Ramazan
- `src/buffer.c`, `src/producer.c`, `src/consumer.c`: Fatih
- `src/log.c`, `src/deadlock.c`, `src/metrics.c`: Yunus
