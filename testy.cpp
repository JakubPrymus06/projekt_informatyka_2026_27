#include <cmath>
#include <cstdio>
#include <string>

#include "model.h"
#include "wyniki.h"

static int wykonane = 0;
static int bledy = 0;

#define SPRAWDZ(warunek)                                                              \
    do {                                                                              \
        ++wykonane;                                                                   \
        if (!(warunek)) {                                                             \
            ++bledy;                                                                  \
            std::printf("BLAD  linia %d: %s\n", __LINE__, #warunek);                   \
        }                                                                             \
    } while (0)

static void testPaletka() {
    Paletka p;
    p.ustawCel(-500.f);
    for (int i = 0; i < 200; ++i) p.aktualizuj(1.f);
    SPRAWDZ(p.x() >= p.szerokosc() / 2 - 0.01f);
    p.ustawCel(5000.f);
    for (int i = 0; i < 200; ++i) p.aktualizuj(1.f);
    SPRAWDZ(p.x() <= SZEROKOSC - p.szerokosc() / 2 + 0.01f);
    float przed = p.szerokosc();
    p.ustawSzeroka(true);
    for (int i = 0; i < 200; ++i) p.aktualizuj(1.f);
    SPRAWDZ(p.szerokosc() > przed + 50.f);
    SPRAWDZ(p.kat(p.x() - 1000.f) < 0.f);
    SPRAWDZ(p.kat(p.x()) == 0.f);
}

static void testCegla() {
    Cegla c(100.f, 100.f, 42.f, 18.f, 2, 3);
    SPRAWDZ(c.zywa());
    c.trafienie(1);
    SPRAWDZ(c.zywa() && c.wytrzymalosc() == 1);
    c.trafienie(1);
    SPRAWDZ(!c.zywa());
    SPRAWDZ(c.srodek().x == 121.f && c.srodek().y == 109.f);
    SPRAWDZ(c.przecina(110.f, 105.f));
    SPRAWDZ(!c.przecina(10.f, 105.f));
    c.opusc(10.f);
    SPRAWDZ(c.y() == 110.f);
}

static void testPilkaSciany() {
    Pilka p({2.f, 300.f});
    p.wystrzel(-1.0f, 5.f);
    SPRAWDZ(p.predkosc().x < 0.f);
    p.odbijOdScian();
    SPRAWDZ(p.predkosc().x > 0.f);
    SPRAWDZ(p.pozycja().x == p.promien());
    Pilka g({100.f, GORA - 10.f});
    g.wystrzel(0.f, 5.f);
    g.odbijOdScian();
    SPRAWDZ(g.predkosc().y > 0.f);
}

static void testPilkaCegla() {
    Cegla c(100.f, 100.f, 42.f, 18.f, 1, 0);
    Pilka spod({121.f, 123.f});
    spod.wystrzel(0.f, 5.f);
    SPRAWDZ(spod.dotyka(c));
    spod.odbijOd(c);
    SPRAWDZ(spod.predkosc().y > 0.f);
    Pilka daleko({300.f, 300.f});
    SPRAWDZ(!daleko.dotyka(c));
}

static void testPilkaPaletka() {
    Paletka pal;
    Pilka p({pal.x(), pal.y() - 3.f});
    p.wystrzel(3.14159265f, 5.f);
    SPRAWDZ(p.predkosc().y > 0.f);
    SPRAWDZ(p.odbijOdPaletki(pal, 5.f, false));
    SPRAWDZ(p.predkosc().y < 0.f);
    SPRAWDZ(!p.przyklejona());
    Pilka m({pal.x() + 10.f, pal.y() - 3.f});
    m.wystrzel(3.14159265f, 5.f);
    SPRAWDZ(m.odbijOdPaletki(pal, 5.f, true));
    SPRAWDZ(m.przyklejona());
    Pilka obok({10.f, pal.y()});
    obok.wystrzel(3.14159265f, 5.f);
    SPRAWDZ(!obok.odbijOdPaletki(pal, 5.f, false));
}

static void testPilkaObrot() {
    Pilka p({200.f, 300.f});
    p.wystrzel(0.f, 5.f);
    Pilka q = p.obrocona(0.5f);
    SPRAWDZ(q.predkosc().x > 0.f);
    SPRAWDZ(std::abs(std::hypot(q.predkosc().x, q.predkosc().y) - 5.f) < 0.001f);
    p.wyrownaj(8.f);
    SPRAWDZ(std::abs(std::hypot(p.predkosc().x, p.predkosc().y) - 8.f) < 0.001f);
    SPRAWDZ(p.liczbaKrokow(8.f, 1.f) >= 3);
}

static void testBonusy() {
    Wektor gdzie{240.f, 300.f};
    SPRAWDZ(Bonus::utworz('?', gdzie) == nullptr);
    for (char s : std::string("WMFLSCHP")) {
        auto b = Bonus::utworz(s, gdzie);
        SPRAWDZ(b != nullptr && b->symbol() == s);
    }
    Rozgrywka r(Tryb::Klasyczny, 1);
    Bonus::utworz('W', gdzie)->zlap(r);
    SPRAWDZ(r.efekt(Efekt::Szeroka) > 0.f);
    Bonus::utworz('F', gdzie)->zlap(r);
    SPRAWDZ(r.efekt(Efekt::Ogien) > 0.f);
    Bonus::utworz('P', gdzie)->zlap(r);
    SPRAWDZ(r.zycia() == 4);
    Bonus::utworz('P', gdzie)->zlap(r);
    Bonus::utworz('P', gdzie)->zlap(r);
    SPRAWDZ(r.zycia() == 5);
    Bonus::utworz('H', gdzie)->zlap(r);
    SPRAWDZ(r.tarcza());
    r.akcja();
    SPRAWDZ(r.pilki().size() == 1);
    Bonus::utworz('M', gdzie)->zlap(r);
    SPRAWDZ(r.pilki().size() == 3);
    Bonus::utworz('M', gdzie)->zlap(r);
    Bonus::utworz('M', gdzie)->zlap(r);
    SPRAWDZ(r.pilki().size() <= 8);
    auto b = Bonus::utworz('L', {240.f, 100.f});
    float przed = b->pozycja().y;
    b->aktualizuj(10.f);
    SPRAWDZ(b->pozycja().y > przed);
    SPRAWDZ(!b->zlapany(r.paletka()));
    Bonus::utworz('S', {r.paletka().x(), r.paletka().y()})->zlap(r);
    SPRAWDZ(Bonus::utworz('S', {r.paletka().x(), r.paletka().y()})->zlapany(r.paletka()));
}

static void testStartRozgrywki() {
    Rozgrywka k(Tryb::Klasyczny, 1);
    SPRAWDZ(k.cegly().size() == 60);
    SPRAWDZ(k.zycia() == 3 && k.poziom() == 1 && k.wynik() == 0);
    SPRAWDZ(k.stan() == Stan::Gotowa);
    SPRAWDZ(k.pilki().size() == 1 && k.pilki()[0].przyklejona());
    k.akcja();
    SPRAWDZ(k.stan() == Stan::Trwa);
    SPRAWDZ(!k.pilki()[0].przyklejona());

    Rozgrywka p(Tryb::Przetrwanie, 1);
    SPRAWDZ(!p.cegly().empty() && p.cegly().size() <= 40);

    Rozgrywka c(Tryb::NaCzas, 1);
    SPRAWDZ(c.czasPozostaly() == 90.f);

    Rozgrywka s(Tryb::Szal, 1);
    SPRAWDZ(s.zycia() == 5);
}

static void testUtrataZycia() {
    Rozgrywka r(Tryb::Klasyczny, 1);
    r.ustawCelPaletki(0.f);
    r.akcja();
    for (int i = 0; i < 20000 && r.zycia() == 3 && r.stan() != Stan::Koniec; ++i) r.aktualizuj(1.f);
    SPRAWDZ(r.zycia() < 3 || r.stan() == Stan::Koniec);
}

static void testKoniecGry() {
    for (Tryb t : {Tryb::Klasyczny, Tryb::Przetrwanie, Tryb::NaCzas, Tryb::Szal}) {
        Rozgrywka r(t, 7);
        r.ustawCelPaletki(0.f);
        for (int i = 0; i < 400000 && r.stan() != Stan::Koniec; ++i) {
            r.akcja();
            r.aktualizuj(1.f);
        }
        SPRAWDZ(r.stan() == Stan::Koniec);
        SPRAWDZ(r.zycia() <= 0 || r.czasPozostaly() <= 0.f || t == Tryb::Przetrwanie);
    }
}

static void testZdarzenia() {
    Rozgrywka r(Tryb::Klasyczny, 1);
    Bonus::utworz('W', {0.f, 0.f})->zlap(r);
    auto z = r.odbierzZdarzenia();
    SPRAWDZ(z.size() == 1 && z[0].typ == Zdarzenie::Typ::Komunikat);
    SPRAWDZ(r.odbierzZdarzenia().empty());
}

static void testWyniki() {
    const std::string plik = "test_wyniki.tmp";
    TabelaWynikow t(plik);
    SPRAWDZ(!t.kwalifikuje(0, 0));
    SPRAWDZ(t.kwalifikuje(0, 10));
    for (int i = 1; i <= 7; ++i) t.dodaj(0, "G" + std::to_string(i), i * 100);
    SPRAWDZ(t.dla(0).size() == MAX_WYNIKOW);
    SPRAWDZ(t.najlepszy(0) == 700);
    SPRAWDZ(t.dla(0).back().score == 300);
    SPRAWDZ(!t.kwalifikuje(0, 250));
    SPRAWDZ(t.kwalifikuje(0, 350));
    SPRAWDZ(t.najlepszy(1) == 0);
    t.zapisz();
    TabelaWynikow t2(plik);
    t2.wczytaj();
    SPRAWDZ(t2.najlepszy(0) == 700);
    SPRAWDZ(t2.dla(0).size() == MAX_WYNIKOW);
    SPRAWDZ(t2.dla(0)[0].name == "G7");
    std::remove(plik.c_str());
}

int main() {
    testPaletka();
    testCegla();
    testPilkaSciany();
    testPilkaCegla();
    testPilkaPaletka();
    testPilkaObrot();
    testBonusy();
    testStartRozgrywki();
    testUtrataZycia();
    testKoniecGry();
    testZdarzenia();
    testWyniki();
    std::printf("Sprawdzen: %d, bledow: %d\n", wykonane, bledy);
    std::printf(bledy == 0 ? "WSZYSTKIE TESTY OK\n" : "SA BLEDY\n");
    return bledy == 0 ? 0 : 1;
}
