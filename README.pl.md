# Mapa CarPlay w wirtualnych zegarach: Delphi MST2 z AID 2 (10,25")

[English](README.md) · **Polski**

> [!WARNING]
> **To działało dokładnie w jednym samochodzie.** Mod zmienia pliki systemowe radia. Błąd albo inna wersja może zostawić Cię bez nawigacji, bez CarPlay
> albo z radiem, które się nie uruchamia. Nie ma żadnej gwarancji. Nie instaluj, jeśli nie umiesz samodzielnie przywrócić swojego radia.
>
> | | Jedyny sprawdzony zestaw |
> |---|---|
> | Samochód | Volkswagen Polo GTI (AW), 2019 |
> | Radio | Delphi Discover Media `3Q0 035 864 C` |
> | Firmware | `MST2_EU_VW_P0879D`, wariant `STD2Nav_EU_VW` |
> | Zegary | Active Info Display 10,25", `2G0 920 790 B` |
> | Telefon | iPhone 18 Pro Max, iOS 27.2.1 |
>
> **Nie dla zegarów 12,3" (AID 1).** Rozmiar obrazu jest ustalany podczas budowania programu. Do AID 1 służy
> [oryginalny projekt](https://github.com/Matze89x/mst2d-carplay-aid). Instalator odrzuci inny firmware, ale **nie potrafi sprawdzić zegarów**.

To fork projektu [Matze89x/mst2d-carplay-aid](https://github.com/Matze89x/mst2d-carplay-aid) (beta.34, commit `9510d15`). Najtrudniejsza część, czyli
droga obrazu CarPlay do zegarów, to dzieło Matze. Ten fork dopasowuje ją do zegarów 10,25" i dodaje to, czego brakowało na co dzień.
Opis autora oryginału jest w [README.upstream.md](README.upstream.md) (po niemiecku i angielsku). Jeśli coś się różni, dla tego forka obowiązuje ta strona.

## Co działa w aucie

- **Mapa CarPlay w zegarach, gdy radio pokazuje coś innego.** Sprawdzone z Mapami Apple, Google Maps i Waze. Obraz ma 1010×376 pikseli, do 15 obrazów na sekundę.
- **Strzałki, odległość i wskazówki** we własnym miejscu zegarów, także przy wyłączonej mapie CarPlay.
- **Kierownica:** zoom, a przytrzymanie OK przełącza widok między „sama mapa” i „ze wskazówkami”.
- **Muzyka:** tytuł, wykonawca i okładka w zegarach. Ekran MEDIA radia pokazuje utwór z CarPlay, przyciski następny, poprzedni, odtwarzanie/pauza i pasek postępu.
- **Źródło dźwięku:** przełączanie między telefonem, CD i radiem działa, a „play” na telefonie przejmuje dźwięk od obu.
- **Ekran CarPlay:** otwiera się po podłączeniu telefonu, przyciskiem APP i z menu, a nie sam z siebie.
- **Menu ustawień** „CarPlay AID” w menu głównym radia, po polsku, angielsku i niemiecku. Większość zmian działa bez odłączania telefonu.

## Znane ograniczenia

- Mapa w zegarach jest **zawsze ciemna**. Jest ustawienie kolorów, ale telefon dotąd na nie nie reagował. Test w dzień nie jest dokończony.
- Pasek postępu na ekranie MEDIA spóźnia się o około sekundę.
- W innych aplikacjach CarPlay nadal pojawiają się banery ze wskazówkami. Nie znalazłem sposobu, żeby wyłączyć je od strony radia.
- Waze zawsze pokazuje wskazówki u góry.
- **Nie sprawdzono:** długich tras (najdłuższe miały około 20 minut), wielu krótkich startów z rzędu, codziennej jazdy bez karty SD, żadnego innego auta.
- „Automatyczne” kolory mapy liczą wschód i zachód słońca dla środka Polski (`DayNight.java`).

## Zanim zaczniesz

Potrzebujesz:

1. Dokładnie takiego radia, firmware'u i zegarów jak w tabeli.
2. **Radia, które uruchamia `delphi.sh` z karty SD** (na przykład po aktywatorze Congo & Duke), albo działającego dostępu root. Ten projekt niczego nie odblokowuje.
3. Własnej kopii firmware'u `MST2_EU_VW_P0879D`. Tutaj go nie ma i proszę o niego nie pytać.
4. Karty SD w formacie FAT32, na której radio może zapisywać, i stabilnego zasilania podczas instalacji.
5. Wypróbowanego wcześniej sposobu na przywrócenie radia.

## Prosty sposób: ZIP z wydania

Niczego nie trzeba kompilować. Cztery pliki na karcie to zmienione pliki firmware'u VW, których nie wolno rozdawać, dlatego tworzy je strona w Twojej
przeglądarce, z Twojego własnego firmware'u:

1. Pobierz `mst2d-carplay-aid2-….zip` z [wydań](https://github.com/orzech1994/mst2d-carplay-aid/releases) i rozpakuj go.
2. Otwórz `make-card.html` w Chrome, Edge albo Firefox. Strona działa bez internetu i niczego nie wysyła.
3. Wpisz numer części zegarów i wskaż pliki `EXTBIN_APPS.bin` i `STDF.bin` ze swojego firmware'u. Strona podaje, w których są folderach.
4. Rozpakuj zapisany `aid2-sd-card.zip` na kartę SD i przejdź do [instalacji](#instalacja).

Strona porównuje oba pliki ze znanymi sumami kontrolnymi. Nie sprawdzi, czy numer zegarów jest prawdziwy.
**Gotowej karty nie przekazuj dalej.**

## Samodzielne budowanie

Sprawdzone na Debianie 13 (także jako WSL w Windows) z clang 19 i z Javą 8. QNX SDK nie jest potrzebne.

```sh
sudo apt install clang lld binutils-arm-none-eabi make curl xz-utils patch python3 nodejs git
git clone -b aid2-p0879d https://github.com/orzech1994/mst2d-carplay-aid.git
cd mst2d-carplay-aid
```

`FW` to folder `MST2_EU_VW_P0879D_MU0879/STD2Nav_EU_VW` z Twojego firmware'u, a `JDK8` to folder z JDK 8.

```sh
# 1. rozpakuj programy radia ze swojego firmware'u
mkdir -p build/fw && tar -xzf "$FW/MMC01/EXTBIN_APPS/1/default/EXTBIN_APPS.bin" -C build/fw
APPS=build/fw/extbin/apps.tmp

# 2. część natywna: pobiera FFmpeg, musl i compiler-rt, sprawdza ich sumy i buduje wszystko do build/native/out
bash native/delphi-qnx/build_all.sh

# 3. część ekranowa (Java)
python3 tools/hmi-classpath.py "$APPS/bin/vwjxe.ifs" build/MIBHMI.jar
sh hmi/build.sh build/MIBHMI.jar "$JDK8"

# 4. paczka na kartę SD (folder build/package nie może jeszcze istnieć)
node tools/build-stage.cjs targets/MST2_EU_VW_P0879D.json "$APPS" "$FW/AP_ZR_NAV2/STDF/1/default/STDF.bin" \
  build/native/out hmi/build/mst2-eu-rgi-hmi.jar build/package --start-path=kette
```

`--start-path=kette` jest potrzebne do strzałek. Krok 4 porównuje Twój firmware ze znanymi sumami kontrolnymi i przerywa przy każdej różnicy.
Ścieżka repozytorium nie może zawierać spacji. Jeśli zawiera, podaj skryptowi `build_all.sh` inny folder roboczy.

ZIP do wydania tworzy `node tools/release/make-release.cjs build/native hmi/build/mst2-eu-rgi-hmi.jar build/release`.

Testy na komputerze: `npm test`, `sh native/delphi-qnx/host_test.sh`, `sh hmi/test.sh "$JDK8"`. `tools/rehearse-install.sh` ćwiczy instalację
i odinstalowanie na kopii plików, bez radia.

## Instalacja

**Z aktywatorem, który uruchamia `delphi.sh`** (karta z ZIP-a):

1. `delphi.sh` i folder `mod` mają leżeć bezpośrednio na karcie. Odłącz iPhone'a, włóż kartę i włącz radio.
2. Zielony ekran: zainstalowane. Wyjmij kartę i uruchom radio ponownie. Czerwony ekran: nie zainstalowano, powód jest na karcie w `status/log.txt`.
   Przed kolejną próbą usuń folder `status`.

Jeśli karta zostanie w radiu, nic więcej się nie dzieje. Wcześniejsza wersja moda jest wymieniana, a ustawienia menu zostają.

**Z dostępem root:**

1. Włóż kartę (z ZIP-a: folder `mod`, zbudowana samodzielnie: zawartość `build/package`), zaloguj się i znajdź ją poleceniem `mount`. Odłącz iPhone'a.
2. Samo sprawdzenie, nic nie zmienia: `ksh install.sh --check` w tym folderze.
3. Instalacja: `ksh install.sh`. Poczekaj na komunikat o udanej instalacji i uruchom radio ponownie.

Instalator robi kopię czterech plików, które zmienia: w radiu i w folderze `sd-backup` obok siebie na karcie. **Zachowaj `sd-backup`.**
Po kilku nieudanych startach mod sam się wyłącza ([docs/SCHUTZ.md](docs/SCHUTZ.md)).

Potem podłącz iPhone'a, otwórz aplikację z mapą i wybierz widok mapy w zegarach. Najpłynniejszy obraz mam z opcją „Obraz bez przeliczania” i 15 obrazami na
sekundę (menu „CarPlay AID”, „Obraz i płynność”).

## Odinstalowanie

- **Z aktywatorem:** na tej samej karcie utwórz folder o nazwie `uninstall`, włóż ją i włącz radio. Po zielonym ekranie wyjmij kartę i uruchom radio ponownie.
- **Z dostępem root:** `ksh uninstall.sh` w tym samym folderze co `install.sh`, a potem ponowne uruchomienie radia.

Skrypt przywraca oryginalne pliki, sprawdza je i usuwa wszystko, co należy do moda. Jeśli radio nie uruchamia się poprawnie, ale dostęp root działa,
zacznij od tego.

## Problemy

Przycisk „Zapisz logi na kartę” (menu „CarPlay AID”, „Informacje”) kopiuje logi na kartę SD. **Przejrzyj je, zanim komuś je wyślesz:** mogą zawierać nazwy ulic,
tytuły utworów i nazwy urządzeń, a zapisane obrazy mapy pokazują, gdzie stało auto.

Problemy z tym forkiem zgłaszaj tutaj, nie autorowi oryginału. Wszystkie przełączniki i pliki opisuje [docs/SCHALTER.md](docs/SCHALTER.md) (po niemiecku i angielsku).

## Podziękowania

- [Matze89x](https://github.com/Matze89x/mst2d-carplay-aid): projekt, na którym zbudowany jest ten fork
- [cartellone99](https://github.com/cartellone99/delphi-carplay-cluster-bridge), [tehfalcon-vw](https://github.com/tehfalcon-vw/mst2-nar-carplay-maps)
  i [KleinDevEur](https://github.com/KleinDevEur/mst2-eu-carplay-maps): wcześniejsze projekty, z których on wyrósł
- [tetesh](https://github.com/tetesh/mst2-delphi-mod): menu ustawień i ustalenia o adresie mapy
- [costyn33l](https://github.com/costyn33l/MST2-Delphi-CP-AA-Maps-Waze-on-VC): łatka do FFmpeg oraz pomysły na ponowne proszenie o utracony obraz i na zapis ostatniej jazdy

Analiza i kod tego forka powstały z pomocą asystenta AI (Claude). Testy w aucie robiłem sam.

## Licencje

- **MIT** ([LICENSE](LICENSE)): kod oryginalnego projektu i zmiany w tym forku.
- **PolyForm Noncommercial 1.0.0**: menu w folderze [`third_party/tetesh-mod-menu/`](third_party/tetesh-mod-menu/). Zbudowany plik jar je zawiera, więc wolno go
  używać **tylko niekomercyjnie**.
- **LGPL-2.1 lub nowsza**: FFmpeg i łatka `native/delphi-qnx/feed/ffmpeg-6.1.5-arm-aligned.patch`.

Szczegóły są w pliku [NOTICE](NOTICE). To niezależny, prywatny projekt. Volkswagen, Apple, CarPlay i pozostałe nazwy należą do ich właścicieli.
