#include "model.h"

#include <algorithm>
#include <cmath>

void Paletka::aktualizuj(float dt) {
    cel_ = std::clamp(cel_, w_ / 2, SZEROKOSC - w_ / 2);
    x_ += (cel_ - x_) * std::min(1.f, .5f * dt);
    float docelowa = szeroka_ ? 150.f : 84.f;
    w_ += (docelowa - w_) * std::min(1.f, .15f * dt);
}

float Paletka::kat(float px) const {
    return std::clamp((px - x_) / (w_ / 2), -1.f, 1.f) * 1.05f;
}

Cegla::Cegla(float x, float y, float w, float h, int wytrzymalosc, int kolor)
    : x_(x), y_(y), w_(w), h_(h), hp_(wytrzymalosc), kolor_(kolor) {}

bool Cegla::przecina(float px, float py) const {
    return px >= x_ && px <= x_ + w_ && py <= y_ + h_ && py >= y_ - 6.f;
}

Pilka Pilka::naPaletce(const Paletka& paletka) {
    Pilka p({paletka.x(), paletka.y() - 8.f});
    p.przyklejona_ = true;
    return p;
}

void Pilka::podazajZaPaletka(const Paletka& paletka) {
    poz_ = {paletka.x() + ox_, paletka.y() - r_ - 1.f};
}

void Pilka::wystrzel(float kat, float szybkosc) {
    vel_ = {szybkosc * std::sin(kat), -szybkosc * std::cos(kat)};
    przyklejona_ = false;
}

Pilka Pilka::obrocona(float kat) const {
    Pilka kopia = *this;
    float m = std::hypot(vel_.x, vel_.y);
    float a = std::atan2(vel_.x, -vel_.y) + kat;
    kopia.wystrzel(a, m);
    return kopia;
}

void Pilka::wyrownaj(float szybkosc) {
    float m = std::hypot(vel_.x, vel_.y);
    if (m < 1e-4f) m = 1.f;
    vel_.x *= szybkosc / m;
    vel_.y *= szybkosc / m;
    float minimum = szybkosc * .28f;
    if (std::abs(vel_.y) < minimum) {
        vel_.y = (vel_.y < 0 ? -1.f : 1.f) * minimum;
        m = std::hypot(vel_.x, vel_.y);
        vel_.x *= szybkosc / m;
        vel_.y *= szybkosc / m;
    }
}

int Pilka::liczbaKrokow(float szybkosc, float dt) const {
    return std::max(1, static_cast<int>(std::ceil(szybkosc * dt / 3.f)));
}

void Pilka::krok(float dt) {
    poz_.x += vel_.x * dt;
    poz_.y += vel_.y * dt;
}

void Pilka::odbijOdScian() {
    if (poz_.x < r_) { poz_.x = r_; vel_.x = std::abs(vel_.x); }
    if (poz_.x > SZEROKOSC - r_) { poz_.x = SZEROKOSC - r_; vel_.x = -std::abs(vel_.x); }
    if (poz_.y < GORA + r_) { poz_.y = GORA + r_; vel_.y = std::abs(vel_.y); }
}

bool Pilka::odbijOdTarczy() {
    if (vel_.y > 0 && poz_.y > WYSOKOSC - 16.f - r_) {
        vel_.y = -std::abs(vel_.y);
        return true;
    }
    return false;
}

bool Pilka::odbijOdPaletki(const Paletka& paletka, float szybkosc, bool przyklej) {
    bool trafiona = vel_.y > 0 && poz_.y + r_ >= paletka.y() && poz_.y - r_ <= paletka.y() + paletka.wysokosc() &&
                    std::abs(poz_.x - paletka.x()) <= paletka.szerokosc() / 2 + r_;
    if (!trafiona) return false;
    float a = paletka.kat(poz_.x);
    vel_ = {szybkosc * std::sin(a), -szybkosc * std::cos(a)};
    poz_.y = paletka.y() - r_;
    if (przyklej) {
        przyklejona_ = true;
        ox_ = poz_.x - paletka.x();
    }
    return true;
}

bool Pilka::dotyka(const Cegla& cegla) const {
    float cx = std::clamp(poz_.x, cegla.x(), cegla.x() + cegla.szerokosc());
    float cy = std::clamp(poz_.y, cegla.y(), cegla.y() + cegla.wysokosc());
    float dx = poz_.x - cx;
    float dy = poz_.y - cy;
    return dx * dx + dy * dy <= r_ * r_;
}

void Pilka::odbijOd(const Cegla& cegla) {
    Wektor c = cegla.srodek();
    float ox = r_ + cegla.szerokosc() / 2 - std::abs(poz_.x - c.x);
    float oy = r_ + cegla.wysokosc() / 2 - std::abs(poz_.y - c.y);
    if (ox < oy) {
        float s = poz_.x < c.x ? -1.f : 1.f;
        vel_.x = s * std::abs(vel_.x);
        poz_.x += s * ox;
    } else {
        float s = poz_.y < c.y ? -1.f : 1.f;
        vel_.y = s * std::abs(vel_.y);
        poz_.y += s * oy;
    }
}

void Pocisk::aktualizuj(float dt) {
    y_ -= 10.f * dt;
    if (y_ < GORA) aktywny_ = false;
}

bool Bonus::zlapany(const Paletka& paletka) const {
    return poz_.y + 8.f >= paletka.y() && poz_.y <= paletka.y() + paletka.wysokosc() + 8.f &&
           std::abs(poz_.x - paletka.x()) < paletka.szerokosc() / 2 + 14.f;
}

void Bonus::zlap(Rozgrywka& rozgrywka) const {
    rozgrywka.komunikat(nazwa());
    zastosuj(rozgrywka);
}

namespace {

class BonusSzeroki : public Bonus {
public:
    using Bonus::Bonus;
    char symbol() const override { return 'W'; }
    const char* nazwa() const override { return Rozgrywka::nazwaEfektu(Efekt::Szeroka); }

protected:
    void zastosuj(Rozgrywka& r) const override {
        r.aktywujEfekt(Efekt::Szeroka, Rozgrywka::maksymalnyCzas(Efekt::Szeroka));
    }
};

class BonusMulti : public Bonus {
public:
    using Bonus::Bonus;
    char symbol() const override { return 'M'; }
    const char* nazwa() const override { return "Multi"; }

protected:
    void zastosuj(Rozgrywka& r) const override { r.rozmnozPilki(); }
};

class BonusOgien : public Bonus {
public:
    using Bonus::Bonus;
    char symbol() const override { return 'F'; }
    const char* nazwa() const override { return Rozgrywka::nazwaEfektu(Efekt::Ogien); }

protected:
    void zastosuj(Rozgrywka& r) const override {
        r.aktywujEfekt(Efekt::Ogien, Rozgrywka::maksymalnyCzas(Efekt::Ogien));
    }
};

class BonusLaser : public Bonus {
public:
    using Bonus::Bonus;
    char symbol() const override { return 'L'; }
    const char* nazwa() const override { return Rozgrywka::nazwaEfektu(Efekt::Laser); }

protected:
    void zastosuj(Rozgrywka& r) const override {
        r.aktywujEfekt(Efekt::Laser, Rozgrywka::maksymalnyCzas(Efekt::Laser));
    }
};

class BonusWolno : public Bonus {
public:
    using Bonus::Bonus;
    char symbol() const override { return 'S'; }
    const char* nazwa() const override { return Rozgrywka::nazwaEfektu(Efekt::Spowolnienie); }

protected:
    void zastosuj(Rozgrywka& r) const override {
        r.aktywujEfekt(Efekt::Spowolnienie, Rozgrywka::maksymalnyCzas(Efekt::Spowolnienie));
    }
};

class BonusMagnes : public Bonus {
public:
    using Bonus::Bonus;
    char symbol() const override { return 'C'; }
    const char* nazwa() const override { return Rozgrywka::nazwaEfektu(Efekt::Magnes); }

protected:
    void zastosuj(Rozgrywka& r) const override {
        r.aktywujEfekt(Efekt::Magnes, Rozgrywka::maksymalnyCzas(Efekt::Magnes));
    }
};

class BonusTarcza : public Bonus {
public:
    using Bonus::Bonus;
    char symbol() const override { return 'H'; }
    const char* nazwa() const override { return "Tarcza"; }

protected:
    void zastosuj(Rozgrywka& r) const override { r.wlaczTarcze(); }
};

class BonusZycie : public Bonus {
public:
    using Bonus::Bonus;
    char symbol() const override { return 'P'; }
    const char* nazwa() const override { return "+Zycie"; }

protected:
    void zastosuj(Rozgrywka& r) const override { r.dodajZycie(); }
};

}

std::unique_ptr<Bonus> Bonus::utworz(char symbol, Wektor poz) {
    switch (symbol) {
        case 'W': return std::make_unique<BonusSzeroki>(poz);
        case 'M': return std::make_unique<BonusMulti>(poz);
        case 'F': return std::make_unique<BonusOgien>(poz);
        case 'L': return std::make_unique<BonusLaser>(poz);
        case 'S': return std::make_unique<BonusWolno>(poz);
        case 'C': return std::make_unique<BonusMagnes>(poz);
        case 'H': return std::make_unique<BonusTarcza>(poz);
        case 'P': return std::make_unique<BonusZycie>(poz);
        default: return nullptr;
    }
}

std::unique_ptr<Bonus> Bonus::losowy(Wektor poz, std::mt19937& los) {
    static const std::string pula = "WWWMMFFLLSCCHP";
    return utworz(pula[std::uniform_int_distribution<std::size_t>(0, pula.size() - 1)(los)], poz);
}

Rozgrywka::Rozgrywka(Tryb tryb, unsigned ziarno) : tryb_(tryb), los_(ziarno) {
    zycia_ = tryb == Tryb::Szal ? 5 : 3;
    zbudujPoziom();
    rozpocznijRunde();
}

float Rozgrywka::losuj() { return std::uniform_real_distribution<float>(0.f, 1.f)(los_); }

float Rozgrywka::szybkosc() const {
    float baza = std::min(8.f, 4.6f + .35f * static_cast<float>(poziom_ - 1));
    return baza * (efekt(Efekt::Spowolnienie) > 0 ? .7f : 1.f);
}

float Rozgrywka::szansaBonusu() const { return tryb_ == Tryb::Szal ? .55f : .2f; }

float Rozgrywka::odstepRzedu() const { return std::max(5.f, 14.f - static_cast<float>(poziom_)); }

float Rozgrywka::czasDoNowegoRzedu() const { return std::max(0.f, odstepRzedu() - zegarRzedu_); }

int Rozgrywka::wytrzymaloscWzoru(int wzor, int r, int c) {
    switch (wzor) {
        case 0: return r < 6 ? (r == 0 ? 2 : 1) : 0;
        case 1: return (r + c) % 2 ? 0 : (r < 2 ? 2 : 1);
        case 2: return (r < 5 && c >= r && c <= 9 - r) ? (r == 0 ? 2 : 1) : 0;
        case 3: return (r < 7 && c % 3 != 1) ? (r < 2 ? 2 : 1) : 0;
        default: {
            float d = std::abs(c - 4.5f) + std::abs(r - 3.5f);
            return (d >= 2.5f && d <= 5.f) ? (d >= 4.5f ? 2 : 1) : 0;
        }
    }
}

void Rozgrywka::zbudujPoziom() {
    cegly_.clear();
    if (tryb_ == Tryb::Przetrwanie) {
        wiersze_ = 0;
        for (int i = 0; i < 4; ++i) dodajRzad();
        wiersze_ = 0;
        poziom_ = 1;
        return;
    }
    int bonus = (poziom_ - 1) / 5;
    int wzor = (poziom_ - 1) % 5;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 10; ++c) {
            int hp = wytrzymaloscWzoru(wzor, r, c);
            if (hp == 0) continue;
            hp = std::min(3, hp + bonus);
            cegly_.emplace_back(MARGINES + c * (SZER_CEGLY + ODSTEP), 80.f + r * (WYS_CEGLY + ODSTEP), SZER_CEGLY,
                                WYS_CEGLY, hp, r);
        }
}

void Rozgrywka::dodajRzad() {
    for (Cegla& c : cegly_) c.opusc(WYS_CEGLY + ODSTEP);
    for (int k = 0; k < 10; ++k) {
        if (losuj() < .12f) continue;
        int hp = losuj() < .25f ? 2 : 1;
        cegly_.emplace_back(MARGINES + k * (SZER_CEGLY + ODSTEP), 80.f, SZER_CEGLY, WYS_CEGLY, hp,
                            wiersze_ % LICZBA_KOLOROW);
    }
    ++wiersze_;
    poziom_ = 1 + wiersze_ / 5;
    for (const Cegla& c : cegly_)
        if (c.y() + c.wysokosc() >= paletka_.y() - 30.f) {
            zakoncz();
            break;
        }
}

void Rozgrywka::rozpocznijRunde() {
    pilki_.clear();
    pilki_.push_back(Pilka::naPaletce(paletka_));
    bonusy_.clear();
    pociski_.clear();
    efekty_.fill(0.f);
    tarcza_ = false;
    stan_ = Stan::Gotowa;
}

void Rozgrywka::zakoncz() { stan_ = Stan::Koniec; }

void Rozgrywka::akcja() {
    if (stan_ == Stan::Koniec) return;
    for (Pilka& p : pilki_)
        if (p.przyklejona()) {
            float kat = (losuj() - .5f) * .4f + (p.przesuniecie() / (paletka_.szerokosc() / 2)) * .4f;
            p.wystrzel(kat, szybkosc());
        }
    if (stan_ == Stan::Gotowa) stan_ = Stan::Trwa;
}

void Rozgrywka::uderz(Cegla& cegla, int obrazenia) {
    cegla.trafienie(obrazenia);
    if (cegla.zywa()) {
        wynik_ += 2;
        return;
    }
    wynik_ += 10 * poziom_;
    zdarzenia_.push_back({Zdarzenie::Typ::Wybuch, cegla.srodek(), cegla.kolor(), ""});
    if (losuj() < szansaBonusu()) bonusy_.push_back(Bonus::losowy(cegla.srodek(), los_));
}

void Rozgrywka::kolizje(Pilka& pilka) {
    pilka.odbijOdScian();
    if (tarcza_ && pilka.odbijOdTarczy()) {
        tarcza_ = false;
        zdarzenia_.push_back({Zdarzenie::Typ::Tarcza, {pilka.pozycja().x, WYSOKOSC - 14.f}, -1, ""});
    }
    pilka.odbijOdPaletki(paletka_, szybkosc(), efekt(Efekt::Magnes) > 0);
    for (Cegla& c : cegly_) {
        if (!c.zywa() || !pilka.dotyka(c)) continue;
        if (efekt(Efekt::Ogien) > 0) {
            uderz(c, 99);
            continue;
        }
        pilka.odbijOd(c);
        uderz(c, 1);
        return;
    }
}

void Rozgrywka::aktualizujPilki(float dt) {
    for (Pilka& p : pilki_) {
        if (p.przyklejona()) {
            p.podazajZaPaletka(paletka_);
            continue;
        }
        float v = szybkosc();
        p.wyrownaj(v);
        int n = p.liczbaKrokow(v, dt);
        for (int i = 0; i < n && !p.przyklejona(); ++i) {
            p.krok(dt / static_cast<float>(n));
            kolizje(p);
        }
    }
    pilki_.erase(std::remove_if(pilki_.begin(), pilki_.end(), [](const Pilka& p) { return p.spadla(); }),
                 pilki_.end());
    if (pilki_.empty()) {
        if (--zycia_ <= 0) zakoncz();
        else rozpocznijRunde();
    }
}

void Rozgrywka::aktualizujPociski(float dt) {
    if (efekt(Efekt::Laser) > 0 && stan_ == Stan::Trwa) {
        chlodzenieLasera_ -= dt / 60.f;
        if (chlodzenieLasera_ <= 0) {
            pociski_.emplace_back(paletka_.x() - paletka_.szerokosc() / 2 + 6.f, paletka_.y());
            pociski_.emplace_back(paletka_.x() + paletka_.szerokosc() / 2 - 6.f, paletka_.y());
            chlodzenieLasera_ = .28f;
        }
    }
    for (Pocisk& p : pociski_) {
        p.aktualizuj(dt);
        for (Cegla& c : cegly_)
            if (c.zywa() && p.aktywny() && c.przecina(p.x(), p.y())) {
                uderz(c, 1);
                p.zdezaktywuj();
            }
    }
    pociski_.erase(std::remove_if(pociski_.begin(), pociski_.end(), [](const Pocisk& p) { return !p.aktywny(); }),
                   pociski_.end());
}

void Rozgrywka::aktualizujBonusy(float dt) {
    std::vector<std::unique_ptr<Bonus>> zostaja;
    for (std::unique_ptr<Bonus>& b : bonusy_) {
        b->aktualizuj(dt);
        if (b->zlapany(paletka_)) {
            b->zlap(*this);
            continue;
        }
        if (!b->poza()) zostaja.push_back(std::move(b));
    }
    bonusy_ = std::move(zostaja);
}

void Rozgrywka::aktualizujTryb(float sekundy) {
    if (stan_ == Stan::Trwa && tryb_ == Tryb::NaCzas) {
        czasPozostaly_ -= sekundy;
        if (czasPozostaly_ <= 0) {
            czasPozostaly_ = 0;
            zakoncz();
        }
    }
    if (stan_ == Stan::Trwa && tryb_ == Tryb::Przetrwanie) {
        zegarRzedu_ += sekundy;
        if (zegarRzedu_ >= odstepRzedu()) {
            zegarRzedu_ = 0;
            dodajRzad();
        }
        if (stan_ == Stan::Trwa && cegly_.empty()) dodajRzad();
    }
    if (stan_ == Stan::Trwa && tryb_ != Tryb::Przetrwanie && cegly_.empty()) {
        stan_ = Stan::Ukonczony;
        zegarUkonczenia_ = 1.6f;
    }
    if (stan_ == Stan::Ukonczony) {
        zegarUkonczenia_ -= sekundy;
        if (zegarUkonczenia_ <= 0) {
            ++poziom_;
            if (tryb_ == Tryb::NaCzas) {
                czasPozostaly_ += 15.f;
                komunikat("Poziom " + std::to_string(poziom_) + "  +15 s");
            } else {
                komunikat("Poziom " + std::to_string(poziom_));
            }
            zbudujPoziom();
            rozpocznijRunde();
        }
    }
}

void Rozgrywka::aktualizuj(float dt) {
    if (stan_ == Stan::Koniec) return;
    paletka_.ustawSzeroka(efekt(Efekt::Szeroka) > 0);
    paletka_.aktualizuj(dt);
    for (float& e : efekty_) e = std::max(0.f, e - dt / 60.f);
    if (stan_ == Stan::Gotowa || stan_ == Stan::Trwa) aktualizujPilki(dt);
    aktualizujPociski(dt);
    aktualizujBonusy(dt);
    cegly_.erase(std::remove_if(cegly_.begin(), cegly_.end(), [](const Cegla& c) { return !c.zywa(); }),
                 cegly_.end());
    aktualizujTryb(dt / 60.f);
}

std::vector<Zdarzenie> Rozgrywka::odbierzZdarzenia() {
    std::vector<Zdarzenie> zdarzenia = std::move(zdarzenia_);
    zdarzenia_.clear();
    return zdarzenia;
}

void Rozgrywka::aktywujEfekt(Efekt e, float sekundy) { efekty_[static_cast<int>(e)] = sekundy; }

void Rozgrywka::rozmnozPilki() {
    std::vector<Pilka> nowe;
    for (const Pilka& p : pilki_) {
        if (p.przyklejona()) continue;
        for (float kat : {.5f, -.5f})
            if (pilki_.size() + nowe.size() < 8) nowe.push_back(p.obrocona(kat));
    }
    pilki_.insert(pilki_.end(), nowe.begin(), nowe.end());
}

void Rozgrywka::dodajZycie() { zycia_ = std::min(5, zycia_ + 1); }

void Rozgrywka::komunikat(const std::string& tekst) {
    zdarzenia_.push_back({Zdarzenie::Typ::Komunikat, {}, 0, tekst});
}

float Rozgrywka::maksymalnyCzas(Efekt e) {
    static const std::array<float, LICZBA_EFEKTOW> czasy{12.f, 8.f, 10.f, 10.f, 14.f};
    return czasy[static_cast<int>(e)];
}

const char* Rozgrywka::nazwaEfektu(Efekt e) {
    static const std::array<const char*, LICZBA_EFEKTOW> nazwy{"Szeroka", "Ogien", "Laser", "Wolno", "Magnes"};
    return nazwy[static_cast<int>(e)];
}

const char* Rozgrywka::nazwaTrybu(Tryb t) {
    static const std::array<const char*, LICZBA_TRYBOW> nazwy{"KLASYCZNY", "PRZETRWANIE", "NA CZAS", "SZAL BONUSOW"};
    return nazwy[static_cast<int>(t)];
}

const char* Rozgrywka::opisTrybu(Tryb t, int linia) {
    static const std::array<std::array<const char*, 2>, LICZBA_TRYBOW> opisy{{
        {"3 zycia, kolejne poziomy", "Zbij wszystkie cegly"},
        {"Cegly opadaja co kilka sekund", "Nie pusc ich do paletki"},
        {"90 sekund na jak najlepszy wynik", "Kazdy poziom to +15 sekund"},
        {"5 zyc, bonusy leca ciagle", "Wszystko dozwolone"},
    }};
    return opisy[static_cast<int>(t)][linia == 0 ? 0 : 1];
}
