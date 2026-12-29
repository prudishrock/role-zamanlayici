# Röle Zamanlayıcı

Dört röleyi haftalık plana göre çalıştıran, tarayıcıdan yönetilen ESP32 cihazı.

## Özellikler

- Gün, saat ve süreyle en fazla 32 kural. Kurallar elektrik kesilince silinmez.
- Panelden elle açma ve kapama. Elle komut 30 dakika sonra kendiliğinden plana döner.
- Saat NTP'den alınır. Saat bilinmiyorsa plan çalışmaz, röleler kapalı kalır.
- Durumu değiştiren istekler parola ister. Parola tanımlı değilse bu istekler reddedilir.

## Genel şema

```mermaid
flowchart LR
    NTP[NTP saati] --> K{Karar}
    P[Haftalık plan<br>flash bellekte] --> K
    W[Web paneli] -->|elle komut, 30 dk| K
    W -->|kural ekle / sil| P
    K --> R[4 röle]
```

Karar sırası: elle komut varsa o geçerlidir. Yoksa saat biliniyorsa plan uygulanır. Saat de bilinmiyorsa röle kapalı kalır.

## Zaman nasıl tutuluyor

Plan "haftanın saniyesi" üzerinden çalışır: Pazartesi 00:00 sıfırdır. Bir kuralın etkin olup olmadığı tek işlemle bulunur:

```
geçen = (şimdi - başlangıç) mod 604800
etkin = geçen < süre
```

Böylece cuma 23:00'te başlayıp cumartesi 01:00'de biten kural da, pazar gecesinden pazartesiye taşan kural da ek koşul gerektirmez.

## Kural biçimi

`günler,saat,süre(dk),röle`

`1111100,08:30,45,1` hafta içi 08:30'da 1. röleyi 45 dakika açar. Günler Pazartesi'den başlar.

## Çalıştırma

**Simülatörde:** [Wokwi](https://wokwi.com) üzerinde yeni bir ESP32 projesi aç. `role-zamanlayici/` içindeki dosyaları ve `wokwi/diagram.json` dosyasını yükle, `.ino` içeriğini `sketch.ino` dosyasına yapıştır.

**Kartta:** `secrets.example.h` dosyasını `secrets.h` adıyla kopyala, Wi-Fi ve panel parolasını yaz, Arduino IDE ile yükle. Panel adresi seri porttan (115200) yazılır.

**Testler:** `make test`

## API

| İstek | İşlev |
| --- | --- |
| `GET /api/state` | Saat, röleler ve kurallar |
| `POST /api/relay` (`id`, `mode=on/off/auto`) | Elle kontrol |
| `POST /api/rules` (`rule`) | Kural ekler |
| `POST /api/rules/delete` (`index`) | Kural siler |

## Durum ve sınırlar

- Plan mantığı bilgisayarda 12 testle doğrulandı. Yazılım Wokwi simülatöründe çalıştırıldı, fiziksel kartta henüz denenmedi.
- Bağlantı HTTP üzerinden, yalnızca yerel ağda kullanılmalı.
- Kurallar 24 saatten uzun olamaz.

Geliştirirken Claude kullanıldı.
