/* Part of the menu of this project, written for mst2d-carplay-aid. It lives in this folder because it is compiled together with files taken from
 * https://github.com/tetesh/mst2-delphi-mod and takes the place of a file of the same name there (same interface, own content).
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

/* Pages, rows and texts of the menu (German, English, Polish). Columns of ITEMS: page, label, kind, target, profile, group, description. */
final class MenuCatalog {
    static final String ROOT = "root";

    static final String[][] PAGES = {
        {"root", "page.root"},
        {"map", "page.map"},
        {"guidance", "page.guidance"},
        {"media", "page.media"},
        {"keys", "page.keys"},
        {"picture", "page.picture"},
        {"status", "page.status"},
    };

    static final String[][] ITEMS = {
        {"root", "page.map", "page", "map", "", "settings", "short.page.map"},
        {"root", "page.guidance", "page", "guidance", "", "settings", "short.page.guidance"},
        {"root", "page.media", "page", "media", "", "settings", "short.page.media"},
        {"root", "page.keys", "page", "keys", "", "settings", "short.page.keys"},
        {"root", "page.picture", "page", "picture", "", "settings", "short.page.picture"},
        {"root", "setting.language", "choice", "settings.language", "", "settings", "short.language"},
        {"root", "setting.reset", "reset", "settings.reset", "", "settings", "short.reset"},
        {"root", "page.status", "page", "status", "", "information", "short.page.status"},
        {"map", "setting.cluster", "toggle", "settings.cluster", "", "", "short.cluster"},
        {"map", "setting.map_view", "choice", "settings.map_view", "", "", "short.map_view"},
        {"map", "setting.night", "choice", "settings.night", "", "", "short.night"},
        {"map", "setting.eta", "toggle", "settings.eta", "", "", "short.eta"},
        {"map", "setting.speedlimit", "toggle", "settings.speedsign", "", "", "short.speedlimit"},
        {"map", "setting.layout", "choice", "settings.layout", "", "", "short.layout"},
        {"map", "setting.view", "choice", "settings.view", "", "", "short.view"},
        {"map", "setting.top", "choice", "settings.top", "", "", "short.top"},
        {"map", "setting.bottom", "choice", "settings.bottom", "", "", "short.bottom"},
        {"map", "setting.side", "choice", "settings.side", "", "", "short.side"},
        {"guidance", "setting.arrows", "toggle", "settings.arrows", "", "", "short.arrows"},
        {"guidance", "setting.text", "choice", "settings.text", "", "", "short.text"},
        {"guidance", "setting.long_text", "choice", "settings.long_text", "", "", "short.long_text"},
        {"media", "setting.nowplaying", "toggle", "settings.nowplaying", "", "", "short.nowplaying"},
        {"media", "setting.cover", "toggle", "settings.cover", "", "", "short.cover"},
        {"media", "setting.mediascreen", "toggle", "settings.mediascreen", "", "", "short.mediascreen"},
        {"keys", "setting.view_key", "choice", "settings.view_key", "", "", "short.view_key"},
        {"keys", "setting.zoom", "choice", "settings.zoom", "", "", "short.zoom"},
        {"picture", "setting.direct", "toggle", "settings.direct", "", "", "short.direct"},
        {"picture", "setting.fps", "choice", "settings.fps", "", "", "short.fps"},
        {"picture", "setting.mainscale", "choice", "settings.mainscale", "", "", "short.mainscale"},
        {"status", "status.guidance", "value", "status.guidance", "", "", ""},
        {"status", "status.track", "value", "status.track", "", "", ""},
        {"status", "status.cover", "value", "status.cover", "", "", ""},
        {"status", "status.protection", "value", "status.protection", "", "", ""},
        {"status", "status.failures", "value", "status.failures", "", "", ""},
        {"status", "identity.installed", "value", "identity.installed", "", "", ""},
        {"status", "identity.hmi", "value", "identity.hmi", "", "", ""},
        {"status", "identity.skin", "value", "identity.skin", "", "", ""},
    };

    /* key, German, English, Polish */
    static final String[][] TEXT = {
        {"page.root", "CarPlay AID", "CarPlay AID", "CarPlay AID"},
        {"page.media", "Musik", "Music", "Muzyka"},
        {"page.map", "Karte im Kombi", "Map in the cluster", "Mapa w zegarach"},
        {"short.page.map", "Ansicht, Ankunftszeit, Lage der Anweisungen, Ausschnitt", "View, arrival time, place of the instructions, map section", "Widok, godzina przyjazdu, miejsce wskaz\u00f3wek, wycinek"},
        {"page.guidance", "Pfeile und Texte", "Arrows and texts", "Strza\u0142ki i teksty"},
        {"short.page.guidance", "Pfeile des Radios neben der Karte und der Text dazu", "Arrows of the radio beside the map and their text", "Strza\u0142ki radia obok mapy i tekst przy nich"},
        {"short.page.media", "Titel, Titelbild, CarPlay im Bild MEDIA", "Track, cover, CarPlay on the MEDIA screen", "Utw\u00f3r, ok\u0142adka, CarPlay na ekranie MEDIA"},
        {"page.keys", "Tasten am Lenkrad", "Steering wheel keys", "Klawisze na kierownicy"},
        {"short.page.keys", "Ansicht wechseln mit OK, Karten-Zoom", "Change the view with OK, map zoom", "Zmiana widoku klawiszem OK, zoom mapy"},
        {"page.picture", "Bild und Tempo", "Picture and speed", "Obraz i p\u0142ynno\u015b\u0107"},
        {"short.page.picture", "Weg des Bildes, Bilder je Sekunde", "Way of the picture, pictures per second", "Droga obrazu, liczba obraz\u00f3w na sekund\u0119"},
        {"page.status", "Information", "Information", "Informacje"},
        {"short.page.status", "Zustand und Version, nichts zum Einstellen", "State and version, nothing to set", "Stan i wersja, bez ustawie\u0144"},
        {"short.cluster", "Aus: keine Karte, Pfeile und Texte bleiben. Das Radio verbindet CarPlay danach kurz neu.", "Off: no map, arrows and texts stay. The radio connects CarPlay again afterwards.", "Wy\u0142\u0105czone: bez mapy, strza\u0142ki i teksty zostaj\u0105. Po zapisaniu CarPlay na chwil\u0119 si\u0119 roz\u0142\u0105czy."},
        {"setting.map_view", "Ansicht der Karte", "Map view", "Widok mapy"},
        {"short.map_view", "Auch mit der Taste OK am Lenkrad.", "Also with the OK key of the steering wheel.", "Zmienisz go te\u017c klawiszem OK na kierownicy."},
        {"choice.c", "Mit Anweisung", "With instructions", "Ze wskaz\u00f3wkami"},
        {"choice.m", "Nur Karte", "Map only", "Sama mapa"},
        {"setting.night", "Farben der Karte", "Map colours", "Kolory mapy"},
        {"short.night", "Automatisch: wie das Auto (Tag-/Nacht-Design, auch im Tunnel), wie die Werkskarte.", "Automatic: as the car (its day/night design, also in a tunnel), like the factory map.", "Automatycznie: jak auto (tryb dzie\u0144/noc, tak\u017ce w tunelu), jak mapa fabryczna."},
        {"choice.day", "Immer hell", "Always light", "Zawsze jasne"},
        {"choice.night", "Immer dunkel", "Always dark", "Zawsze ciemne"},
        {"choice.car", "Auto direkt (DSI)", "Car directly (DSI)", "Auto bezpo\u015brednio (DSI)"},
        {"choice.test", "Farbtest", "Colour test", "Test kolor\u00f3w"},
        {"setting.eta", "Ankunftszeit", "Arrival time", "Godzina przyjazdu"},
        {"short.eta", "Nur in der Ansicht mit Anweisung.", "Only in the view with instructions.", "Tylko w widoku ze wskaz\u00f3wkami."},
        {"setting.speedlimit", "Tempolimit-Schild", "Speed limit sign", "Znak ograniczenia pr\u0119dko\u015bci"},
        {"short.speedlimit", "Zeichnet das Telefon, wenn seine Karten-App es kann. F\u00fcr Autos ohne Schilderkennung.", "Drawn by the phone if its map app can. For cars without sign recognition.", "Rysuje telefon, je\u015bli jego mapy to potrafi\u0105. Dla aut bez rozpoznawania znak\u00f3w."},
        {"setting.layout", "Lage der Anweisung", "Place of the instructions", "Miejsce wskaz\u00f3wek"},
        {"short.layout", "Nur in der Ansicht mit Anweisung. Waze zeigt sie immer oben.", "Only in the view with instructions. Waze always shows them at the top.", "Tylko w widoku ze wskaz\u00f3wkami. Waze zawsze pokazuje je u g\u00f3ry."},
        {"short.view", "Das Radio verbindet CarPlay nach dem Speichern kurz neu.", "The radio connects CarPlay again after Save.", "Po zapisaniu radio na chwil\u0119 roz\u0142\u0105czy i po\u0142\u0105czy CarPlay."},
        {"setting.arrows", "Pfeile des Radios", "Arrows of the radio", "Strza\u0142ki radia"},
        {"short.arrows", "Abbiegepfeil und Entfernung, auch ohne Karte im Kombi.", "Turn arrow and distance, also without the map in the cluster.", "Strza\u0142ka skr\u0119tu i odleg\u0142o\u015b\u0107, tak\u017ce bez mapy w zegarach."},
        {"setting.text", "Text zum Pfeil", "Text for the arrow", "Tekst przy strza\u0142ce"},
        {"short.text", "Was in der Zeile neben dem Pfeil steht.", "What the line beside the arrow says.", "Co pokazuje linia obok strza\u0142ki."},
        {"choice.g", "Anweisung", "Instruction", "Ca\u0142a wskaz\u00f3wka"},
        {"choice.j", "N\u00e4chste Stra\u00dfe", "Next street", "Nast\u0119pna ulica"},
        {"choice.o", "Aktuelle Stra\u00dfe", "Current street", "Obecna ulica"},
        {"setting.long_text", "Lange Texte", "Long texts", "D\u0142ugie teksty"},
        {"short.long_text", "Im Wechsel: der Text in Teilen, jeder 3 Sekunden.", "In turn: the text in parts, each for 3 seconds.", "Na zmian\u0119: tekst w cz\u0119\u015bciach, ka\u017cda przez 3 sekundy."},
        {"setting.mediascreen", "CarPlay im Bild MEDIA", "CarPlay on the MEDIA screen", "CarPlay na ekranie MEDIA"},
        {"short.mediascreen", "MEDIA und USB ohne Stick zeigen den Titel des iPhones und steuern ihn.", "MEDIA and USB without a stick show the track of the iPhone and control it.", "MEDIA i USB bez pendrive'a pokazuj\u0105 utw\u00f3r z iPhone'a i nim steruj\u0105."},
        {"setting.view_key", "Ansicht wechseln mit OK", "Change the view with OK", "Zmiana widoku klawiszem OK"},
        {"short.view_key", "Wechselt zwischen Karte mit Anweisung und nur Karte.", "Changes between the map with instructions and the map only.", "Prze\u0142\u0105cza mi\u0119dzy map\u0105 ze wskaz\u00f3wkami a sam\u0105 map\u0105."},
        {"choice.h", "Halten", "Hold", "Przytrzymanie"},
        {"choice.d", "Zweimal dr\u00fccken", "Press twice", "Dwuklik"},
        {"setting.zoom", "Karten-Zoom am Lenkrad", "Map zoom of the steering wheel", "Zoom mapy z kierownicy"},
        {"short.zoom", "Der Karten-Zoom am Lenkrad zoomt die iPhone-Karte. Umgekehrt: andere Richtung. Geht mit Apple Karten und Google Maps, nicht mit Waze.", "The map zoom of the steering wheel zooms the iPhone map. Reversed: other direction. Works with Apple Maps and Google Maps, not with Waze.", "Zoom mapy z kierownicy przybli\u017ca map\u0119 iPhone'a. Odwrotnie: drugi kierunek. Dzia\u0142a z Mapami Apple i Google, nie z Waze."},
        {"setting.direct", "Bild direkt, ohne Umrechnung", "Picture directly, no conversion", "Obraz bez przeliczania"},
        {"short.direct", "Entlastet das Radio am meisten. Rei\u00dft das Bild zu oft ab, geht es selbst zur\u00fcck.", "Least load for the radio. Goes back by itself when the picture breaks off too often.", "Najmniej obci\u0105\u017ca radio. Gdy obraz zrywa si\u0119 za cz\u0119sto, radio samo wraca do przeliczania."},
        {"setting.fps", "Bilder je Sekunde", "Pictures per second", "Obrazy na sekund\u0119"},
        {"short.fps", "Weniger entlastet das Radio. Danach verbindet es CarPlay kurz neu.", "Fewer take load off the radio. It connects CarPlay again afterwards.", "Mniej odci\u0105\u017ca radio. Po zapisaniu radio na chwil\u0119 roz\u0142\u0105czy i po\u0142\u0105czy CarPlay."},
        {"setting.mainscale", "Radio-Bildschirm: Skalierung (%, iOS 26+)", "Radio screen: scaling (%, iOS 26+)", "Ekran radia: skalowanie (%, iOS 26+)"},
        {"short.mainscale", "Nur ab iOS 26: Mehr passt auf den Bildschirm des Radios. Danach verbindet das Radio CarPlay kurz neu.", "Only iOS 26 and later: more fits on the screen of the radio. The radio connects CarPlay again afterwards.", "Tylko od iOS 26: na ekranie radia mie\u015bci si\u0119 wi\u0119cej. Po zapisaniu radio na chwil\u0119 roz\u0142\u0105czy i po\u0142\u0105czy CarPlay."},
        {"choice.110", "110", "110", "110"},
        {"choice.115", "115", "115", "115"},
        {"choice.125", "125", "125", "125"},
        {"choice.10", "10", "10", "10"},
        {"choice.12", "12", "12", "12"},
        {"choice.15", "15", "15", "15"},
        {"choice.20", "20", "20", "20"},
        {"setting.cluster", "CarPlay im Kombi anbieten", "Offer CarPlay to the cluster", "CarPlay w zegarach"},
        {"setting.view", "Kartenausschnitt", "Map view", "Wycinek mapy"},
        {"choice.w", "Normal", "Normal", "Normalny"},
        {"choice.k", "Auto mittig", "Vehicle centred", "Auto na \u015brodku"},
        {"choice.v", "Mehr Karte", "More map", "Wi\u0119cej mapy"},
        {"choice.z", "Mittig, mehr", "Centre + more", "\u015arodek + wi\u0119cej"},
        {"choice.s", "Mehr Karte +", "More map +", "Wi\u0119cej mapy +"},
        {"choice.y", "Mittig, mehr +", "Centre + more +", "\u015arodek + wi\u0119cej +"},
        {"setting.top", "Oberer Rand der Karte", "Upper edge of the map", "G\u00f3rna kraw\u0119d\u017a mapy"},
        {"short.top", "Das iPhone setzt Schild und Anzeigen unter diese Bildzeile. Danach verbindet das Radio CarPlay kurz neu.", "The iPhone puts sign and displays below this picture row. The radio connects CarPlay again afterwards.", "iPhone umieszcza znak i dane poni\u017cej tego wiersza. Po zapisaniu radio na chwil\u0119 roz\u0142\u0105czy i po\u0142\u0105czy CarPlay."},
        {"setting.bottom", "Unterer Rand der Karte", "Lower edge of the map", "Dolna kraw\u0119d\u017a mapy"},
        {"short.bottom", "Das iPhone l\u00e4sst unten so viele Bildzeilen frei. Danach verbindet das Radio CarPlay kurz neu.", "The iPhone keeps this many picture rows free at the bottom. The radio connects CarPlay again afterwards.", "iPhone zostawia na dole tyle wolnych wierszy. Po zapisaniu radio na chwil\u0119 roz\u0142\u0105czy i po\u0142\u0105czy CarPlay."},
        {"choice.0", "0", "0", "0"},
        {"choice.40", "40", "40", "40"},
        {"choice.60", "60", "60", "60"},
        {"choice.80", "80", "80", "80"},
        {"choice.100", "100", "100", "100"},
        {"choice.120", "120", "120", "120"},
        {"choice.140", "140", "140", "140"},
        {"choice.160", "160", "160", "160"},
        {"choice.n", "Normal", "Normal", "Normalnie"},
        {"choice.u", "Umgekehrt", "Reversed", "Odwrotnie"},
        {"choice.x", "Aus", "Off", "Wy\u0142\u0105czony"},
        {"choice.a", "Im Wechsel", "In turn", "Na zmian\u0119"},
        {"choice.e", "Eine Zeile", "One line", "Jedna linia"},
        {"setting.nowplaying", "Titel und Interpret im Kombi", "Title and artist in the cluster", "Tytu\u0142 i wykonawca w zegarach"},
        {"short.nowplaying", "Statt des Textes Apple CarPlay.", "Instead of the text Apple CarPlay.", "Zamiast napisu Apple CarPlay."},
        {"setting.cover", "Titelbild im Kombi", "Cover art in the cluster", "Ok\u0142adka w zegarach"},
        {"short.cover", "Meldet die Quelle dem Kombi als USB. Braucht Titel und Interpret.", "Reports the source to the cluster as USB. Needs title and artist.", "Zegary dostaj\u0105 \u017ar\u00f3d\u0142o jako USB. Wymaga opcji Tytu\u0142 i wykonawca."},
        {"setting.language", "Sprache / Language", "Language", "J\u0119zyk / Language"},
        {"setting.reset", "Einstellungen zur\u00fccksetzen", "Reset settings", "Przywr\u00f3\u0107 ustawienia"},
        {"short.reset", "Setzt alle Zeilen auf die Werte des Pakets zur\u00fcck. Danach Speichern dr\u00fccken.", "Sets all rows back to the values of the package. Then press Save.", "Przywraca wszystkie wiersze do warto\u015bci pakietu. Potem naci\u015bnij Zapisz."},
        {"short.language", "Automatisch: die Sprache des Radios.", "Automatic: the language of the radio.", "Automatycznie: j\u0119zyk ustawiony w radiu."},
        {"choice.auto", "Automatisch", "Automatic", "Automatycznie"},
        {"choice.pl", "Polski", "Polski", "Polski"},
        {"choice.en", "English", "English", "English"},
        {"choice.de", "Deutsch", "Deutsch", "Deutsch"},
        {"choice.t", "Oben", "Top", "U g\u00f3ry"},
        {"choice.l", "Links", "Left", "Po lewej"},
        {"choice.r", "Rechts", "Right", "Po prawej"},
        {"choice.p", "Mitte", "Centre", "Na \u015brodku"},
        {"setting.side", "Lage der Anzeigen", "Position of the displays", "Po\u0142o\u017cenie wskaza\u0144"},
        {"short.side", "Wo das iPhone Abbiegekarte, Ankunftszeit und Schild hinsetzt. Danach verbindet das Radio CarPlay kurz neu.", "Where the iPhone puts its turn card, arrival time and sign. The radio connects CarPlay again afterwards.", "Gdzie iPhone umieszcza kart\u0119 skr\u0119tu, czas przyjazdu i znak. Po zapisaniu radio na chwil\u0119 roz\u0142\u0105czy i po\u0142\u0105czy CarPlay."},
        {"identity.installed", "Radio und Paket", "Radio and package", "Radio i pakiet"},
        {"identity.hmi", "Stand der Oberfl\u00e4che", "HMI build", "Wersja interfejsu"},
        {"identity.skin", "Skin", "Skin", "Sk\u00f3rka"},
        {"status.protection", "Schutzschalter", "Protection switch", "Bezpiecznik"},
        {"status.protection.on", "Ausgel\u00f6st - alles ruht", "Tripped - everything rests", "Zadzia\u0142a\u0142 - wszystko wstrzymane"},
        {"status.protection.off", "Nicht ausgel\u00f6st", "Not tripped", "Nie zadzia\u0142a\u0142"},
        {"status.guidance", "Pfeil-Daten weitergegeben", "Arrow data passed on", "Przekazane dane strza\u0142ek"},
        {"status.track", "Titel vom iPhone", "Track from the iPhone", "Utw\u00f3r z iPhone'a"},
        {"status.cover", "Titelbild", "Cover art", "Ok\u0142adka"},
        {"status.cover.shown", "Wird dem Kombi angeboten", "Offered to the cluster", "Przekazana do zegar\u00f3w"},
        {"status.cover.file", "Bilddatei da, nicht angeboten", "Picture file there, not offered", "Plik jest, nie przekazano"},
        {"status.cover.none", "Keine Bilddatei", "No picture file", "Brak pliku ok\u0142adki"},
        {"status.failures", "Fehler des Men\u00fcs", "Menu failures", "B\u0142\u0119dy menu"},
        {"service.refresh", "Aktualisieren", "Refresh", "Od\u015bwie\u017c"},
        {"service.logs", "Protokolle auf Karte", "Save logs to card", "Zapisz logi na kart\u0119"},
        {"logs.saving", "Protokolle werden gespeichert, Karte noch nicht entnehmen.", "Saving the logs, leave the card in.", "Zapisuj\u0119 logi, nie wyjmuj jeszcze karty."},
        {"logs.saved", "Gespeichert auf der Karte: logs-from-menu /", "Saved on the card: logs-from-menu /", "Zapisane na karcie: logs-from-menu /"},
        {"logs.nocard", "Keine Karte gefunden. Karte einstecken und noch einmal dr\u00fccken.", "No card found. Put the card in and press again.", "Nie widz\u0119 karty. W\u0142\u00f3\u017c kart\u0119 i naci\u015bnij jeszcze raz."},
        {"logs.failed", "Karte nicht beschreibbar. Karte einstecken und das Radio neu starten.", "The card cannot be written. Leave it in and restart the radio.", "Nie da si\u0119 pisa\u0107 na karcie. Zostaw kart\u0119 i uruchom radio ponownie."},
        {"status.dirty", "Ge\u00e4ndert \u00b7 bitte speichern", "Changed \u00b7 please save", "Zmienione \u00b7 trzeba zapisa\u0107"},
        {"error.not_kept", "Gilt nur bis zum Ausschalten des Radios", "Works only until the radio is switched off", "Dzia\u0142a tylko do wy\u0142\u0105czenia radia"},
        {"ui.active_aid", "Kombi", "Cluster", "Zegary"},
        {"ui.aid_after_restart", "", "", ""},
        {"ui.aid_restart_instructions", "", "", ""},
        {"ui.apply_failed", "Einstellungen wurden nicht \u00fcbernommen", "Settings were not applied", "Nie uda\u0142o si\u0119 zapisa\u0107 ustawie\u0144"},
        {"ui.apply_recovery", "", "", ""},
        {"ui.apply_staged", "", "", ""},
        {"ui.applying", "", "", ""},
        {"ui.back", "Zur\u00fcck", "Back", "Wstecz"},
        {"ui.checking", "", "", ""},
        {"ui.discard", "Verwerfen", "Discard", "Odrzu\u0107"},
        {"ui.discard_exit", "Verwerfen und schlie\u00dfen", "Discard and exit", "Odrzu\u0107 i zamknij"},
        {"ui.edit_again", "Weiter bearbeiten", "Keep editing", "Wr\u00f3\u0107 do edycji"},
        {"ui.editing_not_provided", "", "", ""},
        {"ui.exit_hint", "Speichern verbindet CarPlay kurz neu, wenn eine Einstellung es braucht.", "Save connects CarPlay again for a moment if a setting needs it.", "Je\u015bli zmiana tego wymaga, po zapisaniu radio na chwil\u0119 roz\u0142\u0105czy i po\u0142\u0105czy CarPlay."},
        {"ui.help", "Hilfe", "Help", "Pomoc"},
        {"ui.information", "Information", "Information", "Informacje"},
        {"ui.insets_preset_lock", "", "", ""},
        {"ui.instructions", "Hilfe", "Help", "Pomoc"},
        {"ui.no_data", "Keine Daten", "No data", "Brak danych"},
        {"ui.no_help", "Hier gibt es keine Hilfe", "No help on this page", "Na tym ekranie nie ma pomocy"},
        {"ui.off", "Aus", "Off", "Wy\u0142."},
        {"ui.on", "An", "On", "W\u0142."},
        {"ui.pixels", "px", "px", "px"},
        {"ui.project_credit", "Men\u00fc nach github.com/tetesh/mst2-delphi-mod (Copyright (c) 2026 tetesh)", "Menu based on github.com/tetesh/mst2-delphi-mod (Copyright (c) 2026 tetesh)", "Menu na podstawie github.com/tetesh/mst2-delphi-mod (Copyright (c) 2026 tetesh)"},
        {"ui.reboot_manual", "", "", ""},
        {"ui.reboot_requested", "", "", ""},
        {"ui.restarting", "", "", ""},
        {"ui.save", "Speichern", "Save", "Zapisz"},
        {"ui.saving", "", "", ""},
        {"ui.selected", "Gew\u00e4hlt", "Current selection", "Wybrane"},
        {"ui.settings", "Einstellungen", "Settings", "Ustawienia"},
        {"ui.stopping_projection", "", "", ""},
        {"ui.unsaved", "Nicht gespeicherte \u00c4nderungen", "Unsaved changes", "Niezapisane zmiany"},
    };

    private MenuCatalog() {}

    /** The language of the menu: the choice of the user (de, en, pl or one of MenuLanguages.CODES), or with "auto" the one of the radio; English when there are no texts for it. */
    static String language(String choice, String locale) {
        String wanted = choice == null || "auto".equals(choice) ? locale : choice;
        wanted = wanted == null ? "" : wanted.toLowerCase();
        if (wanted.startsWith("de")) return "de";
        if (wanted.startsWith("pl")) return "pl";
        String two = wanted.length() >= 2 ? wanted.substring(0, 2) : "";
        if ("bs".equals(two)) two = "hr";   // no own texts for Bosnian: the Croatian ones are the nearest
        return MenuLanguages.index(two) >= 0 ? two : "en";
    }

    static boolean visible(String[] item, String activeProfile) {
        return true;
    }

    static String title(String id) {
        for (int i = 0; i < PAGES.length; i++) {
            if (PAGES[i][0].equals(id)) {
                return PAGES[i][1];
            }
        }
        throw new IllegalArgumentException(id);
    }

    static String text(String key, String language) {
        int column = "de".equals(language) ? 1 : "pl".equals(language) ? 3 : 2;
        if (column == 2 && !"en".equals(language)) {
            // one of the further languages (MenuLanguages); a text it does not have is shown in English
            String other = MenuLanguages.text(language, key);
            if (other != null && other.length() > 0) return other;
        }
        for (int i = 0; i < TEXT.length; i++) {
            if (TEXT[i][0].equals(key)) {
                return TEXT[i][column];
            }
        }
        if (key != null && key.startsWith("choice.")) {
            // the name of a further language in the list of languages: always in that language itself
            String name = MenuLanguages.name(key.substring(7));
            if (name != null) return name;
        }
        return key;
    }
}
