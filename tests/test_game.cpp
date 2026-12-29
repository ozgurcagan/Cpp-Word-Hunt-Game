#include "../game.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>

static int basarisiz = 0;
#define KONTROL(kosul)                                                         \
    do {                                                                       \
        if (!(kosul)) {                                                        \
            ++basarisiz;                                                       \
            std::cout << "HATA satir " << __LINE__ << ": " << #kosul << "\n"; \
        }                                                                      \
    } while (0)

int main() {
    const KelimeVerisi elma{"MEYVE", "elma", "Kirmizi veya yesil"};

    {  // harf harf kazanma ve puan
        OyunMotoru o(elma, 6);
        KONTROL(o.gorunen() == "____");
        KONTROL(o.tahminEt("E") == HamleSonucu::DOGRU && o.puan() == 70);
        KONTROL(o.tahminEt("e") == HamleSonucu::TEKRAR && o.can() == 6);
        KONTROL(o.tahminEt("z") == HamleSonucu::YANLIS && o.can() == 5 && o.puan() == 55);
        KONTROL(o.tahminEt("") == HamleSonucu::GECERSIZ);
        KONTROL(o.tahminEt("5") == HamleSonucu::GECERSIZ);
        KONTROL(o.tahminEt("\xC3\xA7") == HamleSonucu::GECERSIZ && o.can() == 5);
        o.tahminEt("l"); o.tahminEt("m"); o.tahminEt("a");
        KONTROL(o.kazandi() && o.bitti());
    }
    {  // kelimenin tamami
        OyunMotoru o(elma, 4);
        KONTROL(o.tahminEt("el") == HamleSonucu::GECERSIZ && o.can() == 4);
        KONTROL(o.tahminEt("alma") == HamleSonucu::YANLIS && o.can() == 3 && o.puan() == 0);
        KONTROL(o.tahminEt("ELMA") == HamleSonucu::DOGRU && o.kazandi() && o.puan() == 60);
    }
    {  // sure ve kaybetme
        OyunMotoru o(elma, 2);
        KONTROL(o.tahminEt("e", 60) == HamleSonucu::DOGRU);
        KONTROL(o.tahminEt("l", 61) == HamleSonucu::SURE_DOLDU && o.can() == 1 && o.gorunen() == "e___");
        KONTROL(o.tahminEt("z") == HamleSonucu::YANLIS && o.bitti() && !o.kazandi());
    }
    {  // ipucu
        OyunMotoru o(elma, 8);
        char harf = 0;
        KONTROL(o.ipucuAl(0, harf) == IpucuSonucu::PUAN_YETMIYOR);
        o.tahminEt("e");
        KONTROL(o.ipucuAl(0, harf) == IpucuSonucu::ACILDI && harf == 'l' && o.puan() == 60);
        KONTROL(o.ipucuAl(0, harf) == IpucuSonucu::KULLANILDI && o.puan() == 60);
        KONTROL(o.tahminEt("l") == HamleSonucu::TEKRAR);
    }
    {  // isim ve profil
        KONTROL(isimGecerli("Ozgur_1") && !isimGecerli("") && !isimGecerli("../x") && !isimGecerli("a b"));
        KONTROL(!isimGecerli(std::string(21, 'a')));
        std::remove("test-oyuncu_profil.txt");
        OyuncuYonetimi a("test-oyuncu");
        a.oyunuIsle(true, 120);
        a.oyunuIsle(false, 40);
        KONTROL(a.kaydet());
        OyuncuYonetimi b("test-oyuncu");
        b.yukle();
        KONTROL(b.oynanan() == 2 && b.kazanilan() == 1 && b.toplamPuan() == 120);
        std::remove("test-oyuncu_profil.txt");
    }
    {  // bozuk satirlar
        std::istringstream s("MEYVE Elma Kirmizi_meyve\neksik satir\n\nMEYVE vi\xC5\x9Fne Eksi\nSEHIR van Kedi\n");
        const auto liste = kelimeleriOku(s);
        KONTROL(liste.size() == 2 && liste[0].kelime == "elma" && liste[0].ipucu == "Kirmizi meyve");
    }
    {  // words.txt: her satir okunuyor, tekrar yok, dort kategori de dolu
        std::ifstream sayac("words.txt"), dosya("words.txt");
        KONTROL(static_cast<bool>(dosya));
        size_t satir = 0;
        for (std::string s; std::getline(sayac, s);)
            if (s.find_first_not_of(" \r\t") != std::string::npos) ++satir;
        const auto liste = kelimeleriOku(dosya);
        KONTROL(liste.size() == satir);
        std::set<std::string> tekil;
        for (const auto& v : liste) tekil.insert(v.kelime);
        KONTROL(tekil.size() == liste.size());
        for (const char* k : {"MEYVE", "SEHIR", "HAYVAN", "TEKNOLOJI"}) {
            KONTROL(!kategoriyeGoreSec(liste, k).empty());
            KONTROL(!kategoriyeGoreSec(yedekKelimeler(), k).empty());
        }
    }
    {  // her zorlukta cizim: tam can bos, sifir can tamam
        for (int can : {4, 6, 8}) {
            KONTROL(std::string(adamAsmaca(can, can)).find('O') == std::string::npos);
            KONTROL(std::string(adamAsmaca(1, can)) != adamAsmaca(0, can));
        }
    }
    std::cout << (basarisiz ? "Testler basarisiz\n" : "Butun testler gecti\n");
    return basarisiz ? 1 : 0;
}
