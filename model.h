#pragma once
#include <array>
#include <memory>
#include <random>
#include <string>
#include <vector>

constexpr float SZEROKOSC = 480.f;
constexpr float WYSOKOSC = 640.f;
constexpr float GORA = 48.f;
constexpr int LICZBA_TRYBOW = 4;
constexpr int LICZBA_EFEKTOW = 5;
constexpr int LICZBA_KOLOROW = 8;

struct Wektor {
    float x = 0.f;
    float y = 0.f;
};

enum class Tryb { Klasyczny, Przetrwanie, NaCzas, Szal };
enum class Stan { Gotowa, Trwa, Ukonczony, Koniec };
enum class Efekt { Szeroka, Ogien, Laser, Spowolnienie, Magnes };

struct Zdarzenie {
    enum class Typ { Wybuch, Tarcza, Komunikat };
    Typ typ;
    Wektor poz;
    int kolor;
    std::string tekst;
};

class Paletka {
public:
    float x() const { return x_; }
    float y() const { return y_; }
    float szerokosc() const { return w_; }
    float wysokosc() const { return h_; }
    void ustawCel(float cel) { cel_ = cel; }
    void ustawSzeroka(bool szeroka) { szeroka_ = szeroka; }
    void aktualizuj(float dt);
    float kat(float px) const;

private:
    float x_ = SZEROKOSC / 2;
    float y_ = 588.f;
    float w_ = 84.f;
    float h_ = 12.f;
    float cel_ = SZEROKOSC / 2;
    bool szeroka_ = false;
};

class Cegla {
public:
    Cegla(float x, float y, float w, float h, int wytrzymalosc, int kolor);
    float x() const { return x_; }
    float y() const { return y_; }
    float szerokosc() const { return w_; }
    float wysokosc() const { return h_; }
    int wytrzymalosc() const { return hp_; }
    int kolor() const { return kolor_; }
    bool zywa() const { return hp_ > 0; }
    Wektor srodek() const { return {x_ + w_ / 2, y_ + h_ / 2}; }
    void trafienie(int obrazenia) { hp_ -= obrazenia; }
    void opusc(float dy) { y_ += dy; }
    bool przecina(float px, float py) const;

private:
    float x_, y_, w_, h_;
    int hp_;
    int kolor_;
};

class Pilka {
public:
    explicit Pilka(Wektor poz, float promien = 6.f) : poz_(poz), r_(promien) {}
    static Pilka naPaletce(const Paletka& paletka);
    Wektor pozycja() const { return poz_; }
    Wektor predkosc() const { return vel_; }
    float promien() const { return r_; }
    bool przyklejona() const { return przyklejona_; }
    float przesuniecie() const { return ox_; }
    bool spadla() const { return poz_.y > WYSOKOSC + 20.f; }
    void podazajZaPaletka(const Paletka& paletka);
    void wystrzel(float kat, float szybkosc);
    Pilka obrocona(float kat) const;
    void wyrownaj(float szybkosc);
    int liczbaKrokow(float szybkosc, float dt) const;
    void krok(float dt);
    void odbijOdScian();
    bool odbijOdTarczy();
    bool odbijOdPaletki(const Paletka& paletka, float szybkosc, bool przyklej);
    bool dotyka(const Cegla& cegla) const;
    void odbijOd(const Cegla& cegla);

private:
    Wektor poz_;
    Wektor vel_;
    float r_;
    bool przyklejona_ = false;
    float ox_ = 0.f;
};

class Pocisk {
public:
    Pocisk(float x, float y) : x_(x), y_(y) {}
    float x() const { return x_; }
    float y() const { return y_; }
    bool aktywny() const { return aktywny_; }
    void zdezaktywuj() { aktywny_ = false; }
    void aktualizuj(float dt);

private:
    float x_, y_;
    bool aktywny_ = true;
};

class Rozgrywka;

class Bonus {
public:
    explicit Bonus(Wektor poz) : poz_(poz) {}
    virtual ~Bonus() = default;
    static std::unique_ptr<Bonus> utworz(char symbol, Wektor poz);
    static std::unique_ptr<Bonus> losowy(Wektor poz, std::mt19937& los);
    Wektor pozycja() const { return poz_; }
    void aktualizuj(float dt) { poz_.y += 2.4f * dt; }
    bool zlapany(const Paletka& paletka) const;
    bool poza() const { return poz_.y > WYSOKOSC + 20.f; }
    void zlap(Rozgrywka& rozgrywka) const;
    virtual char symbol() const = 0;
    virtual const char* nazwa() const = 0;

protected:
    virtual void zastosuj(Rozgrywka& rozgrywka) const = 0;

private:
    Wektor poz_;
};

class Rozgrywka {
public:
    explicit Rozgrywka(Tryb tryb, unsigned ziarno = std::random_device{}());

    void aktualizuj(float dt);
    void ustawCelPaletki(float x) { paletka_.ustawCel(x); }
    void akcja();

    const Paletka& paletka() const { return paletka_; }
    const std::vector<Pilka>& pilki() const { return pilki_; }
    const std::vector<Cegla>& cegly() const { return cegly_; }
    const std::vector<std::unique_ptr<Bonus>>& bonusy() const { return bonusy_; }
    const std::vector<Pocisk>& pociski() const { return pociski_; }
    Tryb tryb() const { return tryb_; }
    Stan stan() const { return stan_; }
    int wynik() const { return wynik_; }
    int zycia() const { return zycia_; }
    int poziom() const { return poziom_; }
    bool tarcza() const { return tarcza_; }
    float czasPozostaly() const { return czasPozostaly_; }
    float czasDoNowegoRzedu() const;
    float efekt(Efekt e) const { return efekty_[static_cast<int>(e)]; }
    std::vector<Zdarzenie> odbierzZdarzenia();

    void aktywujEfekt(Efekt e, float sekundy);
    void rozmnozPilki();
    void wlaczTarcze() { tarcza_ = true; }
    void dodajZycie();
    void komunikat(const std::string& tekst);

    static float maksymalnyCzas(Efekt e);
    static const char* nazwaEfektu(Efekt e);
    static const char* nazwaTrybu(Tryb t);
    static const char* opisTrybu(Tryb t, int linia);

private:
    static constexpr float SZER_CEGLY = 42.f;
    static constexpr float WYS_CEGLY = 18.f;
    static constexpr float ODSTEP = 3.f;
    static constexpr float MARGINES = (SZEROKOSC - (10 * SZER_CEGLY + 9 * ODSTEP)) / 2;

    Tryb tryb_;
    Stan stan_ = Stan::Gotowa;
    std::mt19937 los_;
    Paletka paletka_;
    std::vector<Pilka> pilki_;
    std::vector<Cegla> cegly_;
    std::vector<std::unique_ptr<Bonus>> bonusy_;
    std::vector<Pocisk> pociski_;
    std::vector<Zdarzenie> zdarzenia_;
    std::array<float, LICZBA_EFEKTOW> efekty_{};
    int wynik_ = 0;
    int zycia_ = 3;
    int poziom_ = 1;
    int wiersze_ = 0;
    bool tarcza_ = false;
    float chlodzenieLasera_ = 0.f;
    float zegarUkonczenia_ = 0.f;
    float czasPozostaly_ = 90.f;
    float zegarRzedu_ = 0.f;

    static int wytrzymaloscWzoru(int wzor, int r, int c);
    float losuj();
    float szybkosc() const;
    float szansaBonusu() const;
    float odstepRzedu() const;
    void zbudujPoziom();
    void dodajRzad();
    void rozpocznijRunde();
    void zakoncz();
    void uderz(Cegla& cegla, int obrazenia);
    void kolizje(Pilka& pilka);
    void aktualizujPilki(float dt);
    void aktualizujPociski(float dt);
    void aktualizujBonusy(float dt);
    void aktualizujTryb(float sekundy);
};
