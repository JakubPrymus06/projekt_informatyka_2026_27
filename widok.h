#pragma once
#include <SFML/Graphics.hpp>

#include <cmath>
#include <random>
#include <string>
#include <vector>

#include "model.h"
#include "wyniki.h"

class Menu {
public:
    static constexpr float ODSTEP = 46.f;

    Menu() = default;
    Menu(std::vector<std::string> pozycje, float gora) : pozycje_(std::move(pozycje)), gora_(gora) {}

    const std::vector<std::string>& pozycje() const { return pozycje_; }
    int zaznaczona() const { return zaznaczona_; }
    float gora() const { return gora_; }

    void ustaw(int i) {
        if (i >= 0 && i < static_cast<int>(pozycje_.size())) zaznaczona_ = i;
    }
    void nastepna() { zaznaczona_ = (zaznaczona_ + 1) % static_cast<int>(pozycje_.size()); }
    void poprzednia() {
        int n = static_cast<int>(pozycje_.size());
        zaznaczona_ = (zaznaczona_ + n - 1) % n;
    }
    int trafienie(Wektor p) const {
        for (int i = 0; i < static_cast<int>(pozycje_.size()); ++i)
            if (std::abs(p.y - (gora_ + static_cast<float>(i) * ODSTEP)) <= 20.f &&
                std::abs(p.x - SZEROKOSC / 2) <= 170.f)
                return i;
        return -1;
    }

private:
    std::vector<std::string> pozycje_;
    float gora_ = 0.f;
    int zaznaczona_ = 0;
};

class Widok {
public:
    explicit Widok(sf::RenderWindow& okno) : okno_(okno) {}

    bool zaladujCzcionke();
    void aktualizuj(float dt);
    void dodajZdarzenie(const Zdarzenie& zdarzenie);
    void dodajSmuge(Wektor poz);
    void wyczysc();

    void rozpocznij();
    void zakoncz();
    void rysujMenuGlowne(const Menu& menu);
    void rysujWyborTrybu(const Menu& menu, const TabelaWynikow& wyniki);
    void rysujWyniki(const TabelaWynikow& wyniki, int karta);
    void rysujGre(const Rozgrywka& gra, int rekord, bool nakladki);
    void rysujPauze(const Menu& menu, Tryb tryb);
    void rysujImie(const std::string& imie, int wynik, Tryb tryb);

private:
    struct Czastka {
        sf::Vector2f poz;
        sf::Vector2f wekt;
        float zycie;
        float rozmiar;
        sf::Color kolor;
    };

    sf::RenderWindow& okno_;
    sf::Font czcionka_;
    std::mt19937 los_{std::random_device{}()};
    std::vector<Czastka> czastki_;
    std::string komunikat_;
    float zycieKomunikatu_ = 0.f;

    void prostokat(float x, float y, float w, float h, sf::Color kolor);
    void tekst(const std::string& napis, float x, float y, unsigned rozmiar, sf::Color kolor, int wyrownanie = 1);
    void rozbij(Wektor poz, sf::Color kolor, int ile);
    void rysujPozycje(const Menu& menu);
    void rysujTytul();

    static std::string dopelnij(int wartosc);
    static sf::Color kolorCegly(int indeks);
    static sf::Color kolorBonusu(char symbol);
    static sf::Color kolorEfektu(Efekt efekt);
};
