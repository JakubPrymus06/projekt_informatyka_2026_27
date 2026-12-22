#pragma once
#include <array>
#include <cstddef>
#include <string>
#include <vector>

inline constexpr int TRYBY = 4;
inline constexpr std::size_t MAX_WYNIKOW = 5;

struct Wynik {
    std::string name;
    int score;
};

class TabelaWynikow {
public:
    explicit TabelaWynikow(std::string plik = "highscores.txt");

    void wczytaj();
    void zapisz() const;
    bool kwalifikuje(int tryb, int score) const;
    void dodaj(int tryb, const std::string& name, int score);
    const std::vector<Wynik>& dla(int tryb) const { return t[tryb]; }
    int najlepszy(int tryb) const;

private:
    std::string plik;
    std::array<std::vector<Wynik>, TRYBY> t;
};
