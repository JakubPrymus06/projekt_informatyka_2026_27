#pragma once
#include <SFML/Graphics.hpp>

#include <memory>
#include <string>
#include <vector>

#include "model.h"
#include "widok.h"
#include "wyniki.h"

class Game {
public:
    Game();
    int run();

private:
    enum class Ekran { Menu, Tryby, Wyniki, Gra, Pauza, Imie };

    sf::RenderWindow okno_;
    sf::View widokOkna_;
    Widok widok_;
    TabelaWynikow wyniki_;
    std::unique_ptr<Rozgrywka> gra_;
    Menu menuGlowne_;
    Menu menuTryby_;
    Menu menuPauzy_;
    Ekran ekran_ = Ekran::Menu;
    int tryb_ = 0;
    int karta_ = 0;
    std::string imie_;
    bool koniecObsluzony_ = false;
    float celX_ = SZEROKOSC / 2;
    bool pelnyEkran_ = true;
    bool przelacz_ = false;

    static std::vector<std::string> nazwyTrybow();

    void utworzOkno(bool pelny);
    void aktualizujWidokOkna();
    void obsluzZdarzenia();
    void klawisz(sf::Keyboard::Key klawisz);
    void znak(char32_t kod);
    void klik(Wektor p);
    void najedz(Wektor p);
    void nawiguj(sf::Keyboard::Key klawisz);
    Menu* aktywneMenu();
    void aktywuj(int pozycja);
    void nowaGra(int tryb);
    void akcja();
    void zatwierdzImie();
    void aktualizuj(float dt);
    void rysuj();
    int rekord() const;
};
