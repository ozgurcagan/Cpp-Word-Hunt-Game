#include "game.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

// --- KONSOL ---

enum Renk { GRI = 8, BEYAZ = 15, MAVI = 9, YESIL = 10, TURKUAZ = 11, KIRMIZI = 12, SARI = 14 };

void renkVer(Renk renk) {
    cout.flush();
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), static_cast<WORD>(renk));
#else
    const char* kod = renk == GRI ? "90" : renk == MAVI ? "94" : renk == YESIL ? "92" : renk == TURKUAZ ? "96"
                    : renk == KIRMIZI ? "91" : renk == SARI ? "93" : "0";
    cout << "\033[" << kod << "m";
#endif
}

void ekraniTemizle() {
    cout.flush();
#ifdef _WIN32
    HANDLE konsol = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO bilgi;
    if (!GetConsoleScreenBufferInfo(konsol, &bilgi)) {  // cikti bir dosyaya gidiyor
        cout << "\n";
        return;
    }
    const DWORD hucre = static_cast<DWORD>(bilgi.dwSize.X) * bilgi.dwSize.Y;
    DWORD yazilan;
    FillConsoleOutputCharacterA(konsol, ' ', hucre, {0, 0}, &yazilan);
    FillConsoleOutputAttribute(konsol, bilgi.wAttributes, hucre, {0, 0}, &yazilan);
    SetConsoleCursorPosition(konsol, {0, 0});
#else
    cout << "\033[2J\033[H";
#endif
}

// Girdi biterse (Ctrl+Z, kapanan pencere) false doner, oyun duzgunce kapanir.
bool satirOku(string& satir) {
    cout.flush();
    if (!getline(cin, satir)) return false;
    const size_t bas = satir.find_first_not_of(" \t\r");
    if (bas == string::npos) {
        satir.clear();
    } else {
        satir = satir.substr(bas, satir.find_last_not_of(" \t\r") - bas + 1);
    }
    return true;
}

bool enterBekle(const string& mesaj) {
    renkVer(GRI);
    cout << "\n" << mesaj;
    string bos;
    const bool devam = satirOku(bos);
    renkVer(BEYAZ);
    return devam;
}

string doldur(string metin, size_t genislik) {
    if (metin.size() < genislik) metin.append(genislik - metin.size(), ' ');
    return metin;
}

void kutu(const vector<string>& satirlar, Renk renk) {
    renkVer(renk);
    const string cizgi = "+" + string(50, '-') + "+\n";
    cout << cizgi;
    for (const string& s : satirlar) cout << "| " << doldur(s, 48) << " |\n";
    cout << cizgi;
    renkVer(BEYAZ);
}

// --- EKRANLAR ---

vector<KelimeVerisi> kelimeleriYukle() {
    ifstream dosya("words.txt");
    vector<KelimeVerisi> liste;
    if (dosya) liste = kelimeleriOku(dosya);
    return liste.empty() ? yedekKelimeler() : liste;
}

void oyuncuKarti(const OyuncuYonetimi& oyuncu) {
    kutu({"OYUNCU KARTI", "Isim        : " + oyuncu.isim(), "Oynanan     : " + to_string(oyuncu.oynanan()),
          "Galibiyet   : " + to_string(oyuncu.kazanilan()), "Toplam puan : " + to_string(oyuncu.toplamPuan())},
         SARI);
}

bool secimYap(const string& baslik, const vector<string>& secenekler, size_t& secim) {
    while (true) {
        ekraniTemizle();
        kutu({baslik}, TURKUAZ);
        for (size_t i = 0; i < secenekler.size(); ++i) cout << " [" << i + 1 << "] " << secenekler[i] << "\n";
        renkVer(SARI);
        cout << ">> Seciminiz: ";
        renkVer(BEYAZ);
        string giris;
        if (!satirOku(giris)) return false;
        if (giris.size() == 1 && giris[0] >= '1' && static_cast<size_t>(giris[0] - '1') < secenekler.size()) {
            secim = static_cast<size_t>(giris[0] - '1');
            return true;
        }
    }
}

void oyunEkrani(const OyunMotoru& oyun, const string& mesaj, Renk mesajRengi) {
    ekraniTemizle();
    kutu({"Kategori: " + oyun.veri().kategori, "Uzunluk : " + to_string(oyun.veri().kelime.size()) + " harf",
          "Puan    : " + to_string(oyun.puan()) + "   Can: " + to_string(oyun.can()) + "/" + to_string(oyun.maxCan())},
         MAVI);
    renkVer(KIRMIZI);
    cout << "\n" << adamAsmaca(oyun.can(), oyun.maxCan()) << "\n\n";
    renkVer(BEYAZ);
    cout << "\t";
    for (char c : oyun.gorunen()) cout << c << " ";
    cout << "\n\n";
    renkVer(GRI);
    cout << "Denenen harfler: ";
    for (char c : oyun.denenenler()) cout << c << " ";
    cout << "\n";
    if (!mesaj.empty()) {
        renkVer(mesajRengi);
        cout << "\n" << mesaj << "\n";
    }
    renkVer(SARI);
    cout << "\nHarf ya da kelimenin tamamini yaz. [1] Ipucu (-" << OyunMotoru::IPUCU_BEDELI << " puan)\n>> ";
    renkVer(BEYAZ);
}

// Girdi biterse false doner.
bool oyna(OyuncuYonetimi& oyuncu, const vector<KelimeVerisi>& kelimeler, mt19937& rastgele) {
    static const vector<string> KATEGORILER = {"MEYVE", "SEHIR", "HAYVAN", "TEKNOLOJI", "KARISIK"};
    static const int CANLAR[] = {8, 6, 4};
    size_t kategori = 0, zorluk = 0;
    if (!secimYap("KATEGORI SECIMI", KATEGORILER, kategori)) return false;
    if (!secimYap("ZORLUK SEVIYESI", {"KOLAY (8 can)", "ORTA  (6 can)", "ZOR   (4 can)"}, zorluk)) return false;

    vector<KelimeVerisi> havuz =
        kategoriyeGoreSec(kelimeler, kategori == 4 ? string("HEPSI") : KATEGORILER[kategori]);
    if (havuz.empty()) havuz = kategoriyeGoreSec(yedekKelimeler(), KATEGORILER[kategori]);

    OyunMotoru oyun(havuz[uniform_int_distribution<size_t>(0, havuz.size() - 1)(rastgele)], CANLAR[zorluk]);
    string mesaj;
    Renk mesajRengi = BEYAZ;
    while (!oyun.bitti()) {
        oyunEkrani(oyun, mesaj, mesajRengi);
        const auto baslangic = chrono::steady_clock::now();
        string giris;
        if (!satirOku(giris)) return false;
        const auto sure = chrono::duration_cast<chrono::seconds>(chrono::steady_clock::now() - baslangic).count();

        mesajRengi = KIRMIZI;
        if (giris == "1" && sure <= OyunMotoru::HAMLE_SURESI) {
            char harf = 0;
            switch (oyun.ipucuAl(rastgele(), harf)) {
                case IpucuSonucu::ACILDI:
                    mesajRengi = TURKUAZ;
                    mesaj = "Ipucu: " + oyun.veri().ipucu + ". '" + harf + "' harfi acildi.";
                    break;
                case IpucuSonucu::PUAN_YETMIYOR: mesaj = "Ipucu icin en az 30 puan gerekiyor."; break;
                case IpucuSonucu::KULLANILDI: mesaj = "Bu kelimenin ipucu kullanildi: " + oyun.veri().ipucu; break;
            }
            continue;
        }
        switch (oyun.tahminEt(giris, sure)) {
            case HamleSonucu::DOGRU: mesajRengi = YESIL; mesaj = "Dogru!"; break;
            case HamleSonucu::YANLIS: mesaj = "Yanlis, bir can gitti."; break;
            case HamleSonucu::TEKRAR: mesaj = "Bu harfi zaten denedin."; break;
            case HamleSonucu::GECERSIZ:
                mesaj = "a-z arasi tek harf ya da " + to_string(oyun.veri().kelime.size()) + " harfli bir kelime yaz.";
                break;
            case HamleSonucu::SURE_DOLDU: mesaj = "60 saniye doldu, bir can gitti."; break;
        }
    }

    oyuncu.oyunuIsle(oyun.kazandi(), oyun.puan());
    ekraniTemizle();
    if (oyun.kazandi()) {
        kutu({"KAZANDIN, " + oyuncu.isim() + "!", "Kelime: " + oyun.veri().kelime,
              "Puan  : " + to_string(oyun.puan())}, YESIL);
    } else {
        renkVer(KIRMIZI);
        cout << adamAsmaca(0, oyun.maxCan()) << "\n\n";
        kutu({"KAYBETTIN", "Dogru kelime: " + oyun.veri().kelime}, KIRMIZI);
    }
    oyuncuKarti(oyuncu);
    if (!oyuncu.kaydet()) {
        renkVer(KIRMIZI);
        cout << "Profil dosyasi kaydedilemedi.\n";
        renkVer(BEYAZ);
    }
    return true;
}

int main() {
#ifdef _WIN32
    SetConsoleTitleA("Kelime Avi");
#endif
    mt19937 rastgele(random_device{}() ^
                     static_cast<unsigned>(chrono::high_resolution_clock::now().time_since_epoch().count()));
    const vector<KelimeVerisi> kelimeler = kelimeleriYukle();

    ekraniTemizle();
    kutu({"", "                 KELIME AVI", ""}, TURKUAZ);
    string isim;
    while (true) {
        cout << "\nOyuncu adi (harf, rakam, - ve _, en fazla 20): ";
        if (!satirOku(isim)) return 0;
        if (isimGecerli(isim)) break;
        cout << "Bu ad kullanilamaz.\n";
    }
    OyuncuYonetimi oyuncu(isim);
    oyuncu.yukle();
    cout << "\n";
    oyuncuKarti(oyuncu);
    if (!enterBekle("Baslamak icin Enter'a bas...")) return 0;

    while (oyna(oyuncu, kelimeler, rastgele)) {
        cout << "\nTekrar oynamak ister misin? (e/h): ";
        string cevap;
        if (!satirOku(cevap) || (cevap != "e" && cevap != "E")) break;
    }
    renkVer(BEYAZ);
    cout << "\nGorusuruz!\n";
    return 0;
}
