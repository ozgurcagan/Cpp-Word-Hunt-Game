#ifndef GAME_H
#define GAME_H

#include <chrono>
#include <iosfwd>
#include <string>
#include <vector>

// --- VERI ---

struct KelimeVerisi {
    std::string kategori;
    std::string kelime;
    std::string ipucu;
};

// words.txt satirlarini okur: KATEGORI kelime ipucu_alt_cizgili
// Bozuk satirlari (eksik alan, a-z disinda harf) atlar.
std::vector<KelimeVerisi> kelimeleriOku(std::istream& kaynak);

// words.txt bulunamazsa kullanilan kisa liste.
std::vector<KelimeVerisi> yedekKelimeler();

std::vector<KelimeVerisi> kategoriyeGoreSec(const std::vector<KelimeVerisi>& kelimeler, const std::string& kategori);

// --- OYUNCU ---

// Yalniz harf, rakam, '-' ve '_' kabul edilir, cunku isim dosya adinda kullaniliyor.
bool isimGecerli(const std::string& isim);

class OyuncuYonetimi {
public:
    explicit OyuncuYonetimi(const std::string& isim = "Misafir");

    void yukle();
    bool kaydet() const;
    void oyunuIsle(bool kazandi, int puan);

    const std::string& isim() const { return isim_; }
    int oynanan() const { return oynanan_; }
    int kazanilan() const { return kazanilan_; }
    int toplamPuan() const { return toplamPuan_; }

private:
    std::string dosyaAdi() const { return isim_ + "_profil.txt"; }

    std::string isim_;
    int oynanan_ = 0;
    int kazanilan_ = 0;
    int toplamPuan_ = 0;
};

// --- OYUN KURALLARI ---
// Ekrana hicbir sey yazmaz, bu yuzden testlerde tek basina calisir.

enum class HamleSonucu { DOGRU, YANLIS, TEKRAR, GECERSIZ, SURE_DOLDU };
enum class IpucuSonucu { ACILDI, PUAN_YETMIYOR, KULLANILDI };

class OyunMotoru {
public:
    static const int HAMLE_SURESI = 60;  // saniye
    static const int IPUCU_BEDELI = 30;
    static const int YANLIS_BEDELI = 15;

    OyunMotoru(const KelimeVerisi& veri, int can);

    // gecenSure: oyuncunun bu hamleyi dusundugu saniye
    HamleSonucu tahminEt(const std::string& giris, long long gecenSure = 0);
    // rastgele: kapali harflerden hangisinin acilacagini belirler
    IpucuSonucu ipucuAl(unsigned rastgele, char& acilanHarf);

    bool kazandi() const { return gorunen_ == veri_.kelime; }
    bool bitti() const { return can_ <= 0 || kazandi(); }

    const KelimeVerisi& veri() const { return veri_; }
    const std::string& gorunen() const { return gorunen_; }
    const std::string& denenenler() const { return denenenler_; }
    int can() const { return can_; }
    int maxCan() const { return maxCan_; }
    int puan() const { return puan_; }

private:
    void harfiAc(char harf);
    void yanlis();

    KelimeVerisi veri_;
    std::string gorunen_;
    std::string denenenler_;
    int can_;
    int maxCan_;
    int puan_ = 0;
    bool ipucuKullanildi_ = false;
};

// Kalan cana gore adam asmaca cizimi. Can azaldikca adam tamamlanir.
const char* adamAsmaca(int can, int maxCan);

#endif
