#include "widok.h"

#include <algorithm>
#include <array>
#include <cstdint>

namespace {
const sf::Color INK{21, 18, 59};
const sf::Color BG{27, 23, 80};
const sf::Color PANEL{33, 29, 92};
const sf::Color BONE{243, 239, 224};
const sf::Color DIM{154, 150, 201};
const sf::Color CHIP{45, 40, 128};
const sf::Color HOT{255, 93, 115};
const sf::Color GOLD{255, 201, 60};
const sf::Color MINT{75, 227, 176};
}

bool Widok::zaladujCzcionke() {
    const char* sciezki[] = {
        "assets/arial.ttf",
        "arial.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf",
        "/usr/share/fonts/truetype/msttcorefonts/Arial.ttf",
        "/usr/share/fonts/truetype/msttcorefonts/arial.ttf",
        "/usr/share/fonts/TTF/arial.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    };
    for (const char* sciezka : sciezki)
        if (czcionka_.openFromFile(sciezka)) return true;
    return false;
}

void Widok::aktualizuj(float dt) {
    for (Czastka& c : czastki_) {
        c.poz += c.wekt * dt;
        c.zycie -= .03f * dt;
    }
    czastki_.erase(std::remove_if(czastki_.begin(), czastki_.end(), [](const Czastka& c) { return c.zycie <= 0; }),
                   czastki_.end());
    if (zycieKomunikatu_ > 0) zycieKomunikatu_ -= dt / 60.f;
}

void Widok::rozbij(Wektor poz, sf::Color kolor, int ile) {
    std::uniform_real_distribution<float> rozrzut(-2.f, 2.f);
    std::uniform_real_distribution<float> rozmiar(2.f, 4.f);
    for (int i = 0; i < ile; ++i)
        czastki_.push_back({{poz.x, poz.y}, {rozrzut(los_), rozrzut(los_)}, 1.f, rozmiar(los_), kolor});
}

void Widok::dodajZdarzenie(const Zdarzenie& zdarzenie) {
    switch (zdarzenie.typ) {
        case Zdarzenie::Typ::Wybuch: rozbij(zdarzenie.poz, kolorCegly(zdarzenie.kolor), 10); break;
        case Zdarzenie::Typ::Tarcza: rozbij(zdarzenie.poz, BONE, 14); break;
        case Zdarzenie::Typ::Komunikat:
            komunikat_ = zdarzenie.tekst;
            zycieKomunikatu_ = 1.4f;
            break;
    }
}

void Widok::dodajSmuge(Wektor poz) {
    czastki_.push_back({{poz.x, poz.y}, {0.f, 0.f}, .6f, 4.f, kolorEfektu(Efekt::Ogien)});
}

void Widok::wyczysc() {
    czastki_.clear();
    komunikat_.clear();
    zycieKomunikatu_ = 0.f;
}

std::string Widok::dopelnij(int wartosc) {
    std::string s = std::to_string(wartosc);
    return std::string(s.size() < 5 ? 5 - s.size() : 0, '0') + s;
}

sf::Color Widok::kolorCegly(int indeks) {
    static const std::array<sf::Color, LICZBA_KOLOROW> kolory{{{255, 93, 115},
                                                                {255, 138, 76},
                                                                {255, 201, 60},
                                                                {155, 229, 100},
                                                                {75, 227, 176},
                                                                {91, 184, 255},
                                                                {127, 140, 255},
                                                                {167, 139, 250}}};
    return indeks < 0 ? BONE : kolory[static_cast<std::size_t>(indeks) % kolory.size()];
}

sf::Color Widok::kolorBonusu(char symbol) {
    switch (symbol) {
        case 'W': return {91, 184, 255};
        case 'M': return {255, 201, 60};
        case 'F': return {255, 138, 76};
        case 'L': return {255, 93, 115};
        case 'S': return {167, 139, 250};
        case 'C': return {75, 227, 176};
        case 'H': return {243, 239, 224};
        default: return {255, 122, 200};
    }
}

sf::Color Widok::kolorEfektu(Efekt efekt) {
    switch (efekt) {
        case Efekt::Szeroka: return kolorBonusu('W');
        case Efekt::Ogien: return kolorBonusu('F');
        case Efekt::Laser: return kolorBonusu('L');
        case Efekt::Spowolnienie: return kolorBonusu('S');
        default: return kolorBonusu('C');
    }
}

void Widok::prostokat(float x, float y, float w, float h, sf::Color kolor) {
    sf::RectangleShape r({w, h});
    r.setPosition({x, y});
    r.setFillColor(kolor);
    okno_.draw(r);
}

void Widok::tekst(const std::string& napis, float x, float y, unsigned rozmiar, sf::Color kolor, int wyrownanie) {
    sf::Text t(czcionka_, napis, rozmiar);
    t.setFillColor(kolor);
    sf::FloatRect b = t.getLocalBounds();
    float przesuniecie = wyrownanie == 0 ? 0.f : (wyrownanie == 1 ? b.size.x / 2 : b.size.x);
    t.setOrigin({b.position.x + przesuniecie, b.position.y + b.size.y / 2});
    t.setPosition({x, y});
    okno_.draw(t);
}

void Widok::rozpocznij() {
    okno_.clear(INK);
    prostokat(0, 0, SZEROKOSC, WYSOKOSC, BG);
}

void Widok::zakoncz() { okno_.display(); }

void Widok::rysujPozycje(const Menu& menu) {
    for (int i = 0; i < static_cast<int>(menu.pozycje().size()); ++i) {
        float y = menu.gora() + static_cast<float>(i) * Menu::ODSTEP;
        bool wybrana = i == menu.zaznaczona();
        if (wybrana) {
            prostokat(SZEROKOSC / 2 - 170, y - 20, 340, 40, CHIP);
            prostokat(SZEROKOSC / 2 - 170, y - 20, 4, 40, GOLD);
        }
        tekst(menu.pozycje()[static_cast<std::size_t>(i)], SZEROKOSC / 2, y, 18, wybrana ? BONE : DIM);
    }
}

void Widok::rysujTytul() {
    tekst("POWER", SZEROKOSC / 2, 70, 42, GOLD);
    tekst("BREAKER", SZEROKOSC / 2, 118, 42, BONE);
    const float szer = 42.f;
    const float odstep = 4.f;
    float x0 = (SZEROKOSC - (8 * szer + 7 * odstep)) / 2;
    for (int i = 0; i < 8; ++i) prostokat(x0 + static_cast<float>(i) * (szer + odstep), 150, szer, 10, kolorCegly(i));
}

void Widok::rysujMenuGlowne(const Menu& menu) {
    rysujTytul();
    rysujPozycje(menu);
    tekst("Strzalki + Enter lub mysz   F11 - okno/pelny ekran", SZEROKOSC / 2, WYSOKOSC - 28, 11, DIM);
}

void Widok::rysujWyborTrybu(const Menu& menu, const TabelaWynikow& wyniki) {
    rysujTytul();
    tekst("WYBIERZ TRYB", SZEROKOSC / 2, 183, 14, DIM);
    rysujPozycje(menu);
    int wybrany = menu.zaznaczona();
    if (wybrany < LICZBA_TRYBOW) {
        Tryb tryb = static_cast<Tryb>(wybrany);
        tekst(Rozgrywka::opisTrybu(tryb, 0), SZEROKOSC / 2, 462, 12, BONE);
        tekst(Rozgrywka::opisTrybu(tryb, 1), SZEROKOSC / 2, 484, 12, BONE);
        tekst("REKORD " + dopelnij(wyniki.najlepszy(wybrany)), SZEROKOSC / 2, 524, 13, GOLD);
    }
    tekst("Strzalki + Enter lub mysz", SZEROKOSC / 2, WYSOKOSC - 28, 11, DIM);
}

void Widok::rysujWyniki(const TabelaWynikow& wyniki, int karta) {
    tekst("NAJLEPSZE WYNIKI", SZEROKOSC / 2, 60, 26, GOLD);
    tekst("<   " + std::string(Rozgrywka::nazwaTrybu(static_cast<Tryb>(karta))) + "   >", SZEROKOSC / 2, 115, 18, BONE);
    const std::vector<Wynik>& lista = wyniki.dla(karta);
    for (int i = 0; i < static_cast<int>(MAX_WYNIKOW); ++i) {
        float y = 200.f + static_cast<float>(i) * 56.f;
        bool jest = i < static_cast<int>(lista.size());
        prostokat(60, y - 22, SZEROKOSC - 120, 44, i % 2 ? BG : PANEL);
        tekst(std::to_string(i + 1) + ".", 76, y, 18, i == 0 ? GOLD : DIM, 0);
        tekst(jest ? lista[static_cast<std::size_t>(i)].name : "---", 122, y, 18, jest ? BONE : DIM, 0);
        tekst(jest ? dopelnij(lista[static_cast<std::size_t>(i)].score) : "-----", SZEROKOSC - 76, y, 18,
              i == 0 && jest ? GOLD : BONE, 2);
    }
    tekst("Lewo/prawo - zmiana trybu", SZEROKOSC / 2, WYSOKOSC - 56, 12, DIM);
    tekst("Esc lub klik - wstecz", SZEROKOSC / 2, WYSOKOSC - 34, 12, DIM);
}

void Widok::rysujGre(const Rozgrywka& gra, int rekord, bool nakladki) {
    prostokat(0, 0, SZEROKOSC, GORA, PANEL);
    tekst("WYNIK " + dopelnij(gra.wynik()), 14, 18, 15, BONE, 0);
    tekst("REKORD " + dopelnij(rekord), 14, 38, 11, DIM, 0);
    tekst("POZIOM " + std::to_string(gra.poziom()), SZEROKOSC / 2 + 10, 20, 15, BONE);
    if (gra.tryb() == Tryb::NaCzas) {
        int s = static_cast<int>(std::ceil(gra.czasPozostaly()));
        tekst("CZAS " + std::to_string(s / 60) + ":" + (s % 60 < 10 ? "0" : "") + std::to_string(s % 60),
              SZEROKOSC / 2 + 10, 38, 12, gra.czasPozostaly() < 10.f ? HOT : GOLD);
    } else if (gra.tryb() == Tryb::Przetrwanie) {
        tekst("NOWY RZAD " + std::to_string(static_cast<int>(std::ceil(gra.czasDoNowegoRzedu()))) + "s",
              SZEROKOSC / 2 + 10, 38, 12, GOLD);
    } else {
        tekst(Rozgrywka::nazwaTrybu(gra.tryb()), SZEROKOSC / 2 + 10, 38, 12, DIM);
    }
    for (int i = 0; i < gra.zycia(); ++i) prostokat(SZEROKOSC - 24.f - static_cast<float>(i) * 20.f, 16, 14, 14, HOT);

    for (const Cegla& c : gra.cegly()) {
        prostokat(c.x(), c.y(), c.szerokosc(), c.wysokosc(), kolorCegly(c.kolor()));
        if (c.wytrzymalosc() > 1) {
            sf::RectangleShape ramka({c.szerokosc() - 4, c.wysokosc() - 4});
            ramka.setPosition({c.x() + 2, c.y() + 2});
            ramka.setFillColor(sf::Color::Transparent);
            ramka.setOutlineColor(BONE);
            ramka.setOutlineThickness(-2.f);
            okno_.draw(ramka);
        }
        if (c.wytrzymalosc() > 2) {
            sf::RectangleShape ramka({c.szerokosc() - 10, c.wysokosc() - 10});
            ramka.setPosition({c.x() + 5, c.y() + 5});
            ramka.setFillColor(sf::Color::Transparent);
            ramka.setOutlineColor(INK);
            ramka.setOutlineThickness(-1.5f);
            okno_.draw(ramka);
        }
    }
    if (gra.tarcza()) prostokat(0, WYSOKOSC - 14, SZEROKOSC, 4, BONE);

    for (const Czastka& c : czastki_) {
        sf::Color kolor = c.kolor;
        kolor.a = static_cast<std::uint8_t>(255.f * std::clamp(c.zycie, 0.f, 1.f));
        prostokat(c.poz.x, c.poz.y, c.rozmiar, c.rozmiar, kolor);
    }
    for (const Pocisk& p : gra.pociski()) prostokat(p.x() - 1.5f, p.y() - 10, 3, 12, HOT);
    for (const std::unique_ptr<Bonus>& b : gra.bonusy()) {
        Wektor p = b->pozycja();
        prostokat(p.x - 14, p.y - 8, 28, 16, kolorBonusu(b->symbol()));
        tekst(std::string(1, b->symbol()), p.x, p.y, 12, INK);
    }

    const Paletka& pal = gra.paletka();
    prostokat(pal.x() - pal.szerokosc() / 2, pal.y(), pal.szerokosc(), pal.wysokosc(), BONE);
    if (gra.efekt(Efekt::Laser) > 0) {
        prostokat(pal.x() - pal.szerokosc() / 2 + 3, pal.y() - 5, 6, 6, HOT);
        prostokat(pal.x() + pal.szerokosc() / 2 - 9, pal.y() - 5, 6, 6, HOT);
    }
    if (gra.efekt(Efekt::Magnes) > 0)
        prostokat(pal.x() - pal.szerokosc() / 2 + 6, pal.y() + pal.wysokosc() - 3, pal.szerokosc() - 12, 3, MINT);
    for (const Pilka& p : gra.pilki()) {
        sf::CircleShape kula(p.promien());
        kula.setOrigin({p.promien(), p.promien()});
        kula.setPosition({p.pozycja().x, p.pozycja().y});
        kula.setFillColor(gra.efekt(Efekt::Ogien) > 0 ? kolorEfektu(Efekt::Ogien) : BONE);
        okno_.draw(kula);
    }

    int miejsce = 0;
    for (int i = 0; i < LICZBA_EFEKTOW; ++i) {
        Efekt e = static_cast<Efekt>(i);
        if (gra.efekt(e) <= 0) continue;
        float x = 12.f + static_cast<float>(miejsce++) * 74.f;
        float y = WYSOKOSC - 30.f;
        prostokat(x, y, 66, 14, CHIP);
        prostokat(x, y, 66.f * gra.efekt(e) / Rozgrywka::maksymalnyCzas(e), 14, kolorEfektu(e));
        tekst(Rozgrywka::nazwaEfektu(e), x + 33, y + 7, 10, INK);
    }

    if (zycieKomunikatu_ > 0) {
        sf::Color kolor = GOLD;
        kolor.a = static_cast<std::uint8_t>(255.f * std::min(1.f, zycieKomunikatu_ * 2.f));
        tekst(komunikat_, SZEROKOSC / 2, 320, 24, kolor);
    }
    if (!nakladki) return;
    if (gra.stan() == Stan::Gotowa) {
        tekst(gra.poziom() == 1 && gra.wynik() == 0 ? "Ruch: mysz lub strzalki" : "Przygotuj sie", SZEROKOSC / 2, 430,
              13, DIM);
        tekst("Kliknij lub spacja - start", SZEROKOSC / 2, 454, 15, BONE);
        tekst("P lub Esc - pauza", SZEROKOSC / 2, 478, 11, DIM);
    }
    if (gra.stan() == Stan::Ukonczony) tekst("Poziom ukonczony", SZEROKOSC / 2, 330, 26, MINT);
    if (gra.stan() == Stan::Koniec) {
        prostokat(0, 0, SZEROKOSC, WYSOKOSC, sf::Color(21, 18, 59, 204));
        tekst("KONIEC GRY", SZEROKOSC / 2, 270, 34, HOT);
        tekst(Rozgrywka::nazwaTrybu(gra.tryb()), SZEROKOSC / 2, 310, 13, DIM);
        tekst("Wynik " + std::to_string(gra.wynik()), SZEROKOSC / 2, 345, 18, BONE);
        tekst("Spacja - jeszcze raz", SZEROKOSC / 2, 400, 14, BONE);
        tekst("Esc - menu", SZEROKOSC / 2, 426, 14, DIM);
    }
}

void Widok::rysujPauze(const Menu& menu, Tryb tryb) {
    prostokat(0, 0, SZEROKOSC, WYSOKOSC, sf::Color(21, 18, 59, 200));
    tekst("PAUZA", SZEROKOSC / 2, 200, 38, GOLD);
    tekst(Rozgrywka::nazwaTrybu(tryb), SZEROKOSC / 2, 238, 13, DIM);
    rysujPozycje(menu);
    tekst("P lub Esc - wznow", SZEROKOSC / 2, WYSOKOSC - 28, 11, DIM);
}

void Widok::rysujImie(const std::string& imie, int wynik, Tryb tryb) {
    prostokat(0, 0, SZEROKOSC, WYSOKOSC, sf::Color(21, 18, 59, 215));
    tekst("NOWY REKORD!", SZEROKOSC / 2, 210, 30, GOLD);
    tekst(std::string(Rozgrywka::nazwaTrybu(tryb)) + "  " + std::to_string(wynik), SZEROKOSC / 2, 255, 14, BONE);
    tekst("Wpisz imie:", SZEROKOSC / 2, 320, 14, DIM);
    prostokat(SZEROKOSC / 2 - 120, 345, 240, 50, PANEL);
    tekst(imie + "_", SZEROKOSC / 2, 370, 26, BONE);
    tekst("Litery i cyfry, max 8 znakow", SZEROKOSC / 2, 425, 11, DIM);
    tekst("Enter - zatwierdz", SZEROKOSC / 2, 450, 14, BONE);
}
