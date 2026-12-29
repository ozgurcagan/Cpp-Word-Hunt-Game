#include "game.h"

#include <algorithm>
#include <fstream>
#include <istream>
#include <sstream>

namespace {

std::string kucukHarf(std::string metin) {
    for (char& c : metin)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return metin;
}

bool harfMi(char c) { return c >= 'a' && c <= 'z'; }

bool hepsiHarf(const std::string& metin) { return !metin.empty() && std::all_of(metin.begin(), metin.end(), harfMi); }

}  // namespace

std::vector<KelimeVerisi> kelimeleriOku(std::istream& kaynak) {
    std::vector<KelimeVerisi> liste;
    std::string satir;
    while (std::getline(kaynak, satir)) {
        std::istringstream alanlar(satir);
        KelimeVerisi v;
        if (!(alanlar >> v.kategori >> v.kelime >> v.ipucu)) continue;
        v.kelime = kucukHarf(v.kelime);
        if (!hepsiHarf(v.kelime)) continue;
        std::replace(v.ipucu.begin(), v.ipucu.end(), '_', ' ');
        liste.push_back(v);
    }
    return liste;
}

std::vector<KelimeVerisi> yedekKelimeler() {
    return {
        {"TEKNOLOJI", "bilgisayar", "Kod yazilan makine"},
        {"TEKNOLOJI", "klavye", "Yazi yazma araci"},
        {"TEKNOLOJI", "robot", "Otonom makine"},
        {"MEYVE", "elma", "Kirmizi veya yesil"},
        {"MEYVE", "karpuz", "Disi yesil, ici kirmizi"},
        {"MEYVE", "kiraz", "Sapli kirmizi meyve"},
        {"SEHIR", "ankara", "Baskent"},
        {"SEHIR", "izmir", "Saat kulesi"},
        {"SEHIR", "bursa", "Iskender kebap"},
        {"HAYVAN", "aslan", "Ormanlarin krali"},
        {"HAYVAN", "zurafa", "Uzun boyunlu"},
        {"HAYVAN", "yunus", "Akilli deniz canlisi"},
    };
}

std::vector<KelimeVerisi> kategoriyeGoreSec(const std::vector<KelimeVerisi>& kelimeler, const std::string& kategori) {
    if (kategori == "HEPSI") return kelimeler;
    std::vector<KelimeVerisi> liste;
    for (const auto& v : kelimeler)
        if (v.kategori == kategori) liste.push_back(v);
    return liste;
}

bool isimGecerli(const std::string& isim) {
    if (isim.empty() || isim.size() > 20) return false;
    return std::all_of(isim.begin(), isim.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}

OyuncuYonetimi::OyuncuYonetimi(const std::string& isim) : isim_(isimGecerli(isim) ? isim : "Misafir") {}

void OyuncuYonetimi::yukle() {
    std::ifstream dosya(dosyaAdi());
    int oynanan = 0, kazanilan = 0, puan = 0;
    if (dosya >> oynanan >> kazanilan >> puan) {
        oynanan_ = oynanan;
        kazanilan_ = kazanilan;
        toplamPuan_ = puan;
    }
}

bool OyuncuYonetimi::kaydet() const {
    std::ofstream dosya(dosyaAdi());
    dosya << oynanan_ << "\n" << kazanilan_ << "\n" << toplamPuan_ << "\n";
    return static_cast<bool>(dosya.flush());
}

void OyuncuYonetimi::oyunuIsle(bool kazandi, int puan) {
    ++oynanan_;
    if (kazandi) {
        ++kazanilan_;
        toplamPuan_ += puan;
    }
}

OyunMotoru::OyunMotoru(const KelimeVerisi& veri, int can)
    : veri_(veri), gorunen_(veri.kelime.size(), '_'), can_(can), maxCan_(can) {}

void OyunMotoru::harfiAc(char harf) {
    for (size_t i = 0; i < veri_.kelime.size(); ++i)
        if (veri_.kelime[i] == harf) gorunen_[i] = harf;
}

void OyunMotoru::yanlis() {
    --can_;
    puan_ = std::max(0, puan_ - YANLIS_BEDELI);
}

HamleSonucu OyunMotoru::tahminEt(const std::string& giris, long long gecenSure) {
    if (gecenSure > HAMLE_SURESI) {
        --can_;
        return HamleSonucu::SURE_DOLDU;
    }
    const std::string tahmin = kucukHarf(giris);
    if (!hepsiHarf(tahmin)) return HamleSonucu::GECERSIZ;

    if (tahmin.size() > 1) {  // kelimenin tamami
        if (tahmin.size() != veri_.kelime.size()) return HamleSonucu::GECERSIZ;
        if (tahmin != veri_.kelime) {
            yanlis();
            return HamleSonucu::YANLIS;
        }
        const int kapali = static_cast<int>(std::count(gorunen_.begin(), gorunen_.end(), '_'));
        puan_ += 10 * (can_ + 1) + 5 * kapali;
        gorunen_ = veri_.kelime;
        return HamleSonucu::DOGRU;
    }

    const char harf = tahmin[0];
    if (denenenler_.find(harf) != std::string::npos) return HamleSonucu::TEKRAR;
    denenenler_ += harf;
    if (veri_.kelime.find(harf) == std::string::npos) {
        yanlis();
        return HamleSonucu::YANLIS;
    }
    harfiAc(harf);
    puan_ += 10 * (can_ + 1);
    return HamleSonucu::DOGRU;
}

IpucuSonucu OyunMotoru::ipucuAl(unsigned rastgele, char& acilanHarf) {
    if (ipucuKullanildi_) return IpucuSonucu::KULLANILDI;
    if (puan_ < IPUCU_BEDELI) return IpucuSonucu::PUAN_YETMIYOR;
    std::vector<size_t> kapali;
    for (size_t i = 0; i < gorunen_.size(); ++i)
        if (gorunen_[i] == '_') kapali.push_back(i);
    acilanHarf = veri_.kelime[kapali[rastgele % kapali.size()]];
    harfiAc(acilanHarf);
    denenenler_ += acilanHarf;
    puan_ -= IPUCU_BEDELI;
    ipucuKullanildi_ = true;
    return IpucuSonucu::ACILDI;
}

const char* adamAsmaca(int can, int maxCan) {
    static const char* const RESIMLER[7] = {
        "  +---+\n  |   |\n  O   |\n /|\\  |\n / \\  |\n      |\n=========",
        "  +---+\n  |   |\n  O   |\n /|\\  |\n /    |\n      |\n=========",
        "  +---+\n  |   |\n  O   |\n /|\\  |\n      |\n      |\n=========",
        "  +---+\n  |   |\n  O   |\n /|   |\n      |\n      |\n=========",
        "  +---+\n  |   |\n  O   |\n  |   |\n      |\n      |\n=========",
        "  +---+\n  |   |\n  O   |\n      |\n      |\n      |\n=========",
        "  +---+\n  |   |\n      |\n      |\n      |\n      |\n=========",
    };
    if (can <= 0 || maxCan <= 0) return RESIMLER[0];
    // Tam can bos daragaci, son can neredeyse tamamlanmis adam.
    const int sira = (can * 6 + maxCan - 1) / maxCan;
    return RESIMLER[std::min(sira, 6)];
}
