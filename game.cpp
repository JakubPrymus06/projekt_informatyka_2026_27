#include "game.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <optional>

Game::Game()
    : widok_(okno_),
      menuGlowne_({"GRAJ", "NAJLEPSZE WYNIKI", "WYJDZ"}, 270.f),
      menuTryby_(nazwyTrybow(), 215.f),
      menuPauzy_({"WZNOW", "RESTART", "MENU GLOWNE"}, 290.f) {
    utworzOkno(true);
    wyniki_.wczytaj();
}

std::vector<std::string> Game::nazwyTrybow() {
    std::vector<std::string> nazwy;
    for (int i = 0; i < LICZBA_TRYBOW; ++i) nazwy.push_back(Rozgrywka::nazwaTrybu(static_cast<Tryb>(i)));
    nazwy.push_back("WSTECZ");
    return nazwy;
}

int Game::run() {
    if (!widok_.zaladujCzcionke()) {
        std::fprintf(stderr, "Nie znaleziono czcionki. Wrzuc plik arial.ttf do folderu assets obok programu.\n");
        return 1;
    }
    sf::Clock zegar;
    while (okno_.isOpen()) {
        float dt = std::min(2.5f, zegar.restart().asSeconds() * 60.f);
        obsluzZdarzenia();
        if (przelacz_) {
            przelacz_ = false;
            utworzOkno(!pelnyEkran_);
        }
        if (ekran_ == Ekran::Gra) aktualizuj(dt);
        rysuj();
    }
    return 0;
}

void Game::utworzOkno(bool pelny) {
    pelnyEkran_ = pelny;
    if (pelny) {
        okno_.create(sf::VideoMode::getDesktopMode(), "Power Breaker", sf::State::Fullscreen);
    } else {
        sf::Vector2u pulpit = sf::VideoMode::getDesktopMode().size;
        unsigned wysokosc = std::min(900u, pulpit.y * 85 / 100);
        okno_.create(sf::VideoMode({wysokosc * 3 / 4, wysokosc}), "Power Breaker", sf::Style::Default,
                     sf::State::Windowed);
    }
    okno_.setFramerateLimit(60);
    aktualizujWidokOkna();
}

void Game::aktualizujWidokOkna() {
    sf::Vector2u rozmiar = okno_.getSize();
    float okna = static_cast<float>(rozmiar.x) / static_cast<float>(std::max(1u, rozmiar.y));
    float planszy = SZEROKOSC / WYSOKOSC;
    float szer = 1.f, wys = 1.f, x = 0.f, y = 0.f;
    if (okna > planszy) {
        szer = planszy / okna;
        x = (1.f - szer) / 2.f;
    } else {
        wys = okna / planszy;
        y = (1.f - wys) / 2.f;
    }
    widokOkna_ = sf::View(sf::FloatRect({0.f, 0.f}, {SZEROKOSC, WYSOKOSC}));
    widokOkna_.setViewport(sf::FloatRect({x, y}, {szer, wys}));
    okno_.setView(widokOkna_);
}

void Game::obsluzZdarzenia() {
    while (const std::optional zdarzenie = okno_.pollEvent()) {
        if (zdarzenie->is<sf::Event::Closed>()) {
            okno_.close();
        } else if (zdarzenie->is<sf::Event::Resized>()) {
            aktualizujWidokOkna();
        } else if (zdarzenie->is<sf::Event::FocusLost>()) {
            if (ekran_ == Ekran::Gra && gra_->stan() != Stan::Koniec) {
                ekran_ = Ekran::Pauza;
                menuPauzy_.ustaw(0);
            }
        } else if (const auto* k = zdarzenie->getIf<sf::Event::KeyPressed>()) {
            klawisz(k->code);
        } else if (const auto* t = zdarzenie->getIf<sf::Event::TextEntered>()) {
            znak(t->unicode);
        } else if (const auto* m = zdarzenie->getIf<sf::Event::MouseMoved>()) {
            sf::Vector2f p = okno_.mapPixelToCoords(m->position);
            celX_ = p.x;
            najedz({p.x, p.y});
        } else if (const auto* b = zdarzenie->getIf<sf::Event::MouseButtonPressed>()) {
            if (b->button == sf::Mouse::Button::Left) {
                sf::Vector2f p = okno_.mapPixelToCoords(b->position);
                klik({p.x, p.y});
            }
        }
    }
}

void Game::klawisz(sf::Keyboard::Key klawisz) {
    using K = sf::Keyboard::Key;
    if (klawisz == K::F11) {
        przelacz_ = true;
        return;
    }
    switch (ekran_) {
        case Ekran::Gra:
            if (klawisz == K::Space) {
                akcja();
            } else if (klawisz == K::Escape || klawisz == K::P) {
                if (gra_->stan() == Stan::Koniec) {
                    ekran_ = Ekran::Menu;
                    menuGlowne_.ustaw(0);
                } else {
                    ekran_ = Ekran::Pauza;
                    menuPauzy_.ustaw(0);
                }
            }
            break;
        case Ekran::Pauza:
            if (klawisz == K::Escape || klawisz == K::P) ekran_ = Ekran::Gra;
            else nawiguj(klawisz);
            break;
        case Ekran::Imie:
            if (klawisz == K::Backspace && !imie_.empty()) imie_.pop_back();
            else if (klawisz == K::Enter) zatwierdzImie();
            break;
        case Ekran::Wyniki:
            if (klawisz == K::Left || klawisz == K::A) {
                karta_ = (karta_ + LICZBA_TRYBOW - 1) % LICZBA_TRYBOW;
            } else if (klawisz == K::Right || klawisz == K::D) {
                karta_ = (karta_ + 1) % LICZBA_TRYBOW;
            } else if (klawisz == K::Escape || klawisz == K::Enter || klawisz == K::Space) {
                ekran_ = Ekran::Menu;
                menuGlowne_.ustaw(1);
            }
            break;
        default:
            nawiguj(klawisz);
            break;
    }
}

void Game::znak(char32_t kod) {
    if (ekran_ != Ekran::Imie || imie_.size() >= 8) return;
    if (kod < 128 && std::isalnum(static_cast<int>(kod))) imie_ += static_cast<char>(std::toupper(static_cast<int>(kod)));
}

void Game::nawiguj(sf::Keyboard::Key klawisz) {
    using K = sf::Keyboard::Key;
    Menu* menu = aktywneMenu();
    if (menu == nullptr) return;
    if (klawisz == K::Up || klawisz == K::W) {
        menu->poprzednia();
    } else if (klawisz == K::Down || klawisz == K::S) {
        menu->nastepna();
    } else if (klawisz == K::Enter || klawisz == K::Space) {
        aktywuj(menu->zaznaczona());
    } else if (klawisz == K::Escape && ekran_ == Ekran::Tryby) {
        ekran_ = Ekran::Menu;
        menuGlowne_.ustaw(0);
    }
}

Menu* Game::aktywneMenu() {
    switch (ekran_) {
        case Ekran::Menu: return &menuGlowne_;
        case Ekran::Tryby: return &menuTryby_;
        case Ekran::Pauza: return &menuPauzy_;
        default: return nullptr;
    }
}

void Game::klik(Wektor p) {
    celX_ = p.x;
    if (ekran_ == Ekran::Gra) {
        akcja();
    } else if (ekran_ == Ekran::Wyniki) {
        if (p.y < 150.f) {
            karta_ = (karta_ + (p.x < SZEROKOSC / 2 ? LICZBA_TRYBOW - 1 : 1)) % LICZBA_TRYBOW;
        } else {
            ekran_ = Ekran::Menu;
            menuGlowne_.ustaw(1);
        }
    } else if (Menu* menu = aktywneMenu()) {
        int trafiona = menu->trafienie(p);
        if (trafiona >= 0) {
            menu->ustaw(trafiona);
            aktywuj(trafiona);
        }
    }
}

void Game::najedz(Wektor p) {
    if (Menu* menu = aktywneMenu()) menu->ustaw(menu->trafienie(p));
}

void Game::aktywuj(int pozycja) {
    switch (ekran_) {
        case Ekran::Menu:
            if (pozycja == 0) {
                ekran_ = Ekran::Tryby;
                menuTryby_.ustaw(0);
            } else if (pozycja == 1) {
                ekran_ = Ekran::Wyniki;
                karta_ = tryb_;
            } else {
                okno_.close();
            }
            break;
        case Ekran::Tryby:
            if (pozycja < LICZBA_TRYBOW) {
                nowaGra(pozycja);
                ekran_ = Ekran::Gra;
            } else {
                ekran_ = Ekran::Menu;
                menuGlowne_.ustaw(0);
            }
            break;
        case Ekran::Pauza:
            if (pozycja == 0) {
                ekran_ = Ekran::Gra;
            } else if (pozycja == 1) {
                nowaGra(tryb_);
                ekran_ = Ekran::Gra;
            } else {
                ekran_ = Ekran::Menu;
                menuGlowne_.ustaw(0);
            }
            break;
        default:
            break;
    }
}

void Game::nowaGra(int tryb) {
    tryb_ = tryb;
    gra_ = std::make_unique<Rozgrywka>(static_cast<Tryb>(tryb));
    koniecObsluzony_ = false;
    imie_.clear();
    widok_.wyczysc();
}

void Game::akcja() {
    if (gra_->stan() == Stan::Koniec) nowaGra(tryb_);
    else gra_->akcja();
}

void Game::zatwierdzImie() {
    wyniki_.dodaj(tryb_, imie_.empty() ? "GRACZ" : imie_, gra_->wynik());
    wyniki_.zapisz();
    ekran_ = Ekran::Gra;
}

void Game::aktualizuj(float dt) {
    using K = sf::Keyboard::Key;
    float kierunek = 0.f;
    if (sf::Keyboard::isKeyPressed(K::Left) || sf::Keyboard::isKeyPressed(K::A)) kierunek -= 1.f;
    if (sf::Keyboard::isKeyPressed(K::Right) || sf::Keyboard::isKeyPressed(K::D)) kierunek += 1.f;
    celX_ = std::clamp(celX_ + kierunek * 9.f * dt, 0.f, SZEROKOSC);

    gra_->ustawCelPaletki(celX_);
    gra_->aktualizuj(dt);
    widok_.aktualizuj(dt);
    for (const Zdarzenie& zdarzenie : gra_->odbierzZdarzenia()) widok_.dodajZdarzenie(zdarzenie);
    if (gra_->efekt(Efekt::Ogien) > 0)
        for (const Pilka& pilka : gra_->pilki()) widok_.dodajSmuge(pilka.pozycja());

    if (gra_->stan() == Stan::Koniec && !koniecObsluzony_) {
        koniecObsluzony_ = true;
        if (wyniki_.kwalifikuje(tryb_, gra_->wynik())) {
            imie_.clear();
            ekran_ = Ekran::Imie;
        }
    }
}

int Game::rekord() const { return std::max(wyniki_.najlepszy(tryb_), gra_->wynik()); }

void Game::rysuj() {
    widok_.rozpocznij();
    switch (ekran_) {
        case Ekran::Menu: widok_.rysujMenuGlowne(menuGlowne_); break;
        case Ekran::Tryby: widok_.rysujWyborTrybu(menuTryby_, wyniki_); break;
        case Ekran::Wyniki: widok_.rysujWyniki(wyniki_, karta_); break;
        case Ekran::Gra: widok_.rysujGre(*gra_, rekord(), true); break;
        case Ekran::Pauza:
            widok_.rysujGre(*gra_, rekord(), false);
            widok_.rysujPauze(menuPauzy_, gra_->tryb());
            break;
        case Ekran::Imie:
            widok_.rysujGre(*gra_, rekord(), false);
            widok_.rysujImie(imie_, gra_->wynik(), gra_->tryb());
            break;
    }
    widok_.zakoncz();
}
