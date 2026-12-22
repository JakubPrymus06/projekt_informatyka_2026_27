# Power Breaker

Prosta gra zręcznościowa (brick breaker) napisana w C++17 z biblioteką SFML 3.1.0. Powstała jako Etap I projektu na zajęcia. Sama gra nie jest tu najważniejsza, chodziło o to, żeby na jej przykładzie poćwiczyć programowanie obiektowe: klasy, hermetyzację, polimorfizm, zarządzanie obiektami i testowanie.

Odbijasz piłkę paletką i rozbijasz cegły. Z niektórych cegieł wypada bonus. Są cztery tryby gry, menu, pauza, pełny ekran i tabela najlepszych wyników.

## Jak się gra

Paletką ruszasz myszką albo strzałkami (A i D też działają). Spacja albo kliknięcie rozpoczyna rundę i wystrzeliwuje piłkę. P albo Esc to pauza, a F11 przełącza pełny ekran i okno. W menu poruszasz się strzałkami i Enterem albo myszką. Gdy przełączysz się do innego okna (Alt+Tab), gra sama się zatrzymuje.

Po przegranej Spacja zaczyna od nowa, a Esc wraca do menu. Jeśli wynik trafi do tabeli, gra poprosi o imię (litery i cyfry, do 8 znaków).

### Tryby

- **Klasyczny**: 3 życia, kolejne poziomy, każdy z innym ułożeniem cegieł. Co pięć poziomów cegły są trochę wytrzymalsze.
- **Przetrwanie**: cegły cały czas opadają, co kilka sekund dochodzi nowy rząd. Przegrywasz, gdy cegły dojdą do paletki albo skończą się życia.
- **Na czas**: 90 sekund na jak największy wynik, za każdy ukończony poziom dostajesz 15 sekund więcej.
- **Szał bonusów**: 5 żyć i bonusy wypadają z ponad połowy cegieł.

Za zbitą cegłę dostajesz 10 punktów razy numer poziomu, za samo trafienie cegły, która jeszcze stoi, 2 punkty. Dla każdego trybu zapamiętuje się 5 najlepszych wyników.

### Bonusy

| Litera | Co robi | Jak długo |
|---|---|---|
| W | szersza paletka | 12 s |
| M | każda piłka dzieli się na trzy (maks. 8 piłek) | od razu |
| F | ognista piłka przebija cegły | 8 s |
| L | paletka strzela laserem | 10 s |
| S | piłka leci wolniej | 10 s |
| C | piłka przykleja się do paletki i czeka na wystrzał | 14 s |
| H | tarcza na dole, odbija piłkę raz | do odbicia |
| P | dodatkowe życie (maks. 5) | od razu |

Aktywne bonusy czasowe widać jako paski na dole ekranu.

## Co jest w którym pliku

```
main.cpp       tylko uruchamia grę
game.h/.cpp    klasa Game: okno, zdarzenia, przełączanie ekranów
widok.h/.cpp   rysowanie (Widok) i menu (Menu)
model.h/.cpp   cała logika gry: Paletka, Pilka, Cegla, Pocisk, Bonus, Rozgrywka
wyniki.h/.cpp  tabela wyników i zapis do pliku
testy.cpp      testy
run.bat        budowanie, uruchamianie i testy
```

## Jak to jest zbudowane

`Rozgrywka` (w `model.cpp`) to cała logika jednej gry: poziomy, życia, punkty, tryby, kolizje, bonusy. Nie zna SFML-a i nie wie nic o oknie. Używa własnej prostej struktury `Wektor` zamiast `sf::Vector2f`. Dzięki temu można ją uruchomić w testach bez żadnej grafiki.

`Widok` tylko rysuje to, co dostanie od `Rozgrywki`, i do tego trzyma efekty, które są czystą ozdobą (iskry po zbiciu cegły, napis z komunikatem). Model nie wywołuje widoku. Zamiast tego odkłada krótkie zdarzenia (wybuch cegły, odbicie od tarczy, komunikat), a `Game` je odbiera i przekazuje dalej.

`Game` pilnuje okna i tego, który ekran jest teraz aktywny (menu, wybór trybu, wyniki, gra, pauza, wpisywanie imienia). Przerabia też wejście z klawiatury i myszy na wywołania metod modelu.

Klasy modelu mają prywatne pola i udostępniają tylko to, co potrzebne. Piłka sama odbija się od ścian, paletki i cegieł, cegła sama liczy trafienia, a paletka sama dochodzi do pozycji wskazanej przez mysz. `Rozgrywka` tylko to wszystko spina.

Bonusy to klasy pochodne od abstrakcyjnego `Bonus` (osiem sztuk, ukryte w `model.cpp`), trzymane w `std::vector<std::unique_ptr<Bonus>>`. Każda klasa wie, jak zadziałać na `Rozgrywkę`, więc nie ma jednego wielkiego `switch` po rodzajach bonusów. Obiekty są zarządzane tylko przez `std::vector` i `unique_ptr`, nie ma ręcznego `new` ani `delete`. Bieżąca gra siedzi w `Game` w `unique_ptr<Rozgrywka>` i przy każdej nowej grze powstaje od nowa.

Plansza ma zawsze rozmiar 480x640 i jest skalowana na cały ekran z zachowaniem proporcji, więc na szerokim monitorze po bokach są ciemne pasy. Czas w grze liczy się w jednostkach "jedna klatka przy 60 FPS", dzięki czemu gra chodzi tak samo na wolniejszych i szybszych komputerach.


## Testy

```bat
run.bat test
```

Testy w `testy.cpp` nie potrzebują SFML-a, bo sprawdzają tylko model i tabelę wyników. Własny mały makro `SPRAWDZ` zlicza sprawdzenia i błędy, a program kończy się kodem różnym od zera, jeśli coś nie przejdzie. Testowane jest m.in.:

- paletka nie wychodzi poza planszę i poszerza się po bonusie,
- piłka odbija się od ściany, sufitu, cegły i paletki, przykleja się i rozdziela przy multiballu,
- każdy z ośmiu bonusów robi to, co powinien,
- start każdego trybu, utrata życia i zakończenie gry w każdym trybie,
- tabela wyników: kwalifikacja, sortowanie, limit pięciu miejsc, zapis i odczyt z pliku.

Rysowanie i obsługa okna (`Widok`, `Game`) nie mają automatycznych testów, bo potrzebują prawdziwego okna. Tę część sprawdza się ręcznie, uruchamiając grę i przechodząc przez menu, wszystkie tryby i bonusy.

## Jak coś dodać

**Nowy bonus.** W `model.cpp` napisz klasę pochodną od `Bonus` (`symbol()`, `nazwa()`, `zastosuj()`), dopisz ją w `Bonus::utworz` i w puli losowania w `Bonus::losowy`, a w `Widok::kolorBonusu` dodaj jej kolor. Jeśli bonus działa przez jakiś czas, trzeba jeszcze dodać nowy `Efekt` i uzupełnić tablice w `Rozgrywka::maksymalnyCzas`, `nazwaEfektu` oraz `Widok::kolorEfektu`.

**Nowy tryb.** Dodaj go do `enum class Tryb` i zwiększ `LICZBA_TRYBOW` w `model.h` oraz `TRYBY` w `wyniki.h`. Potem uzupełnij `nazwaTrybu` i `opisTrybu` i dopisz same zasady w `Rozgrywka` (głównie `aktualizujTryb`). Menu i tabela wyników biorą listę trybów z modelu, więc ich nie trzeba ruszać.

**Nowy poziom.** Wystarczy kolejny wzór w `Rozgrywka::wytrzymaloscWzoru`.

## Czego brakuje

- Nie ma dźwięku.
- Napisy w grze są bez polskich znaków (np. "WZNOW"), bo `sf::Text` dostaje zwykłe `std::string`, a UTF-8 wymagałby dodatkowej konwersji.
- Czcionka Arial nie jest dołączona do projektu. `run.bat` kopiuje ją z Windowsa.
