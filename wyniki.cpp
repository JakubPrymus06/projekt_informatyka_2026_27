#include "wyniki.h"

#include <algorithm>
#include <fstream>
#include <utility>

TabelaWynikow::TabelaWynikow(std::string p) : plik(std::move(p)) {}

static void sortuj(std::vector<Wynik>& v) {
    std::stable_sort(v.begin(), v.end(), [](const Wynik& a, const Wynik& b) { return a.score > b.score; });
    if (v.size() > MAX_WYNIKOW) v.erase(v.begin() + MAX_WYNIKOW, v.end());
}

void TabelaWynikow::wczytaj() {
    for (auto& v : t) v.clear();
    std::ifstream in(plik);
    int tryb, score;
    std::string name;
    while (in >> tryb >> score >> name)
        if (tryb >= 0 && tryb < TRYBY) t[tryb].push_back({name, score});
    for (auto& v : t) sortuj(v);
}

void TabelaWynikow::zapisz() const {
    std::ofstream out(plik);
    for (int m = 0; m < TRYBY; ++m)
        for (const Wynik& w : t[m]) out << m << ' ' << w.score << ' ' << w.name << '\n';
}

bool TabelaWynikow::kwalifikuje(int tryb, int score) const {
    if (score <= 0) return false;
    const auto& v = t[tryb];
    return v.size() < MAX_WYNIKOW || score > v.back().score;
}

void TabelaWynikow::dodaj(int tryb, const std::string& name, int score) {
    t[tryb].push_back({name, score});
    sortuj(t[tryb]);
}

int TabelaWynikow::najlepszy(int tryb) const { return t[tryb].empty() ? 0 : t[tryb].front().score; }
