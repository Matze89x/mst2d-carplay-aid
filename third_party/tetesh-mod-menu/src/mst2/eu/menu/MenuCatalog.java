/* Part of the menu of this project, written for mst2d-carplay-aid. It lives in this folder because it is compiled together with files taken from
 * https://github.com/tetesh/mst2-delphi-mod and takes the place of a file of the same name there (same interface, own content).
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

/* Pages, rows and texts of the menu (German and English). Columns of ITEMS: page, label, kind, target, profile, group, description. */
final class MenuCatalog {
    static final String ROOT = "root";

    static final String[][] PAGES = {
        {"root", "page.root"},
        {"display", "page.display"},
        {"guidance", "page.guidance"},
        {"media", "page.media"},
        {"test", "page.test"},
        {"identity", "page.identity"},
        {"status", "page.status"},
    };

    static final String[][] ITEMS = {
        {"root", "page.display", "page", "display", "", "settings", ""},
        {"root", "page.guidance", "page", "guidance", "", "settings", ""},
        {"root", "page.media", "page", "media", "", "settings", ""},
        {"root", "page.test", "page", "test", "", "settings", ""},
        {"root", "page.identity", "page", "identity", "", "information", ""},
        {"root", "page.status", "page", "status", "", "information", ""},
        {"display", "setting.cluster", "toggle", "settings.cluster", "", "", "short.cluster"},
        {"display", "setting.map", "toggle", "settings.map", "", "", "short.map"},
        {"display", "setting.layout", "choice", "settings.layout", "", "", "short.layout"},
        {"display", "setting.eta", "toggle", "settings.eta", "", "", "short.eta"},
        {"display", "setting.speedlimit", "toggle", "settings.speedlimit", "", "", "short.speedlimit"},
        {"guidance", "setting.arrows", "toggle", "settings.arrows", "", "", "short.arrows"},
        {"guidance", "setting.street_current", "toggle", "settings.street_current", "", "", "short.street_current"},
        {"media", "setting.nowplaying", "toggle", "settings.nowplaying", "", "", "short.nowplaying"},
        {"media", "setting.cover", "toggle", "settings.cover", "", "", "short.cover"},
        {"test", "setting.own_stream", "toggle", "settings.own_stream", "", "", "short.own_stream"},
        {"test", "setting.stage", "choice", "settings.stage", "", "", "short.stage"},
        {"test", "setting.extern", "toggle", "settings.extern", "", "", "short.extern"},
        {"test", "setting.prescale", "toggle", "settings.prescale", "", "", "short.prescale"},
        {"test", "setting.limit", "toggle", "settings.limit", "", "", "short.limit"},
        {"test", "setting.guard", "toggle", "settings.guard", "", "", "short.guard"},
        {"test", "setting.neon", "toggle", "settings.neon", "", "", "short.neon"},
        {"identity", "identity.installed", "value", "identity.installed", "", "", ""},
        {"identity", "identity.hmi", "value", "identity.hmi", "", "", ""},
        {"identity", "identity.skin", "value", "identity.skin", "", "", ""},
        {"status", "status.protection", "value", "status.protection", "", "", ""},
        {"status", "status.guidance", "value", "status.guidance", "", "", ""},
        {"status", "status.track", "value", "status.track", "", "", ""},
        {"status", "status.cover", "value", "status.cover", "", "", ""},
        {"status", "status.failures", "value", "status.failures", "", "", ""},
    };

    /* key, German, English */
    static final String[][] TEXT = {
        {"page.root", "CarPlay AID", "CarPlay AID"},
        {"page.display", "Kombi-Anzeige", "Cluster display"},
        {"page.guidance", "Pfeile", "Turn arrows"},
        {"page.media", "Musik", "Music"},
        {"page.test", "Versuche", "Experiments"},
        {"page.identity", "Installiert", "Installed"},
        {"page.status", "Zustand", "Status"},
        {"setting.cluster", "CarPlay im Kombi anbieten", "Offer CarPlay to the cluster"},
        {"short.cluster", "Aus: Das Radio verh\u00e4lt sich wie ab Werk.", "Off: the radio behaves as from the factory."},
        {"setting.map", "Karte statt Anweisungskarten", "Map instead of instruction cards"},
        {"short.map", "An: Kartenbild. Aus: nur Abbiegehinweise.", "On: map picture. Off: turn instructions only."},
        {"setting.layout", "Lage der Anweisungen", "Position of instructions"},
        {"short.layout", "Wirkt nur bei Anweisungskarten.", "Only used with instruction cards."},
        {"setting.eta", "Ankunftszeit zeigen", "Show arrival time"},
        {"short.eta", "Ankunftszeit im Bild des iPhones.", "Arrival time in the iPhone picture."},
        {"setting.speedlimit", "Tempolimit zeigen", "Show speed limit"},
        {"short.speedlimit", "Tempolimit im Bild des iPhones.", "Speed limit in the iPhone picture."},
        {"setting.arrows", "Werks-Pfeile im Kombi", "Factory arrows in the cluster"},
        {"short.arrows", "Abbiegepfeil und Distanz vom iPhone.", "Turn arrow and distance from the iPhone."},
        {"setting.street_current", "Aktuelle Stra\u00dfe zuerst", "Current street first"},
        {"short.street_current", "Aus: zuerst die Stra\u00dfe, in die abgebogen wird.", "Off: the street you turn into comes first."},
        {"setting.nowplaying", "Titel und Interpret im Kombi", "Title and artist in the cluster"},
        {"short.nowplaying", "Statt des Textes Apple CarPlay.", "Instead of the text Apple CarPlay."},
        {"setting.own_stream", "Eigener Bildstrom", "Own picture stream"},
        {"short.own_stream", "Versuch. Gilt nach dem Speichern sofort.", "Experiment. Works right after saving."},
        {"setting.prescale", "Bild vorab verkleinern", "Fit the picture beforehand"},
        {"short.prescale", "Aus: verkleinern wie bis beta.32, im Kartenprogramm.", "Off: fit as up to beta.32, inside the map program."},
        {"setting.stage", "Teststufe Kartenbild", "Test stage map picture"},
        {"short.stage", "Automatik nimmt den besten Weg und geht bei Fehlern selbst zur\u00fcck. Gilt ab dem n\u00e4chsten Bild.", "Automatic takes the best way and steps back by itself on faults. Works from the next picture."},
        {"setting.extern", "Decoder als eigenes Programm", "Decoder as a program of its own"},
        {"short.extern", "Ein Fehler im Decoder trifft dann nicht das Kartenprogramm. Z\u00e4hlt nur bei Teststufe Einzelschalter.", "A fault in the decoder then does not hit the map program. Counts only with test stage single switches."},
        {"setting.limit", "Datenbremse 3500 kbit/s", "Data limit 3500 kbit/s"},
        {"short.limit", "H\u00e4lt ein Bild l\u00e4nger, wenn zu viele Daten zum Kombi gehen.", "Keeps a picture longer when too much data goes to the cluster."},
        {"setting.guard", "Absturzschutz Decoder", "Decoder crash guard"},
        {"short.guard", "F\u00e4ngt Fehler im Decoder ab, statt das Radio neu zu starten.", "Catches decoder faults instead of restarting the radio."},
        {"setting.neon", "Schneller Decoder (Versuch)", "Fast decoder (experiment)"},
        {"short.neon", "NEON. Nur mit Absturzschutz. Gilt ab dem n\u00e4chsten Bild.", "NEON. Only with the crash guard. Works from the next picture."},
        {"setting.cover", "Titelbild im Kombi (Versuch)", "Cover art in the cluster (experiment)"},
        {"short.cover", "Meldet die Quelle dem Kombi als USB. Braucht Titel und Interpret.", "Reports the source to the cluster as USB. Needs title and artist."},
        {"choice.0", "Automatik", "Automatic"},
        {"choice.1", "1: eigenes Programm", "1: own program"},
        {"choice.2", "2: eigenes Programm, schnell", "2: own program, fast"},
        {"choice.3", "3: wie 2 mit Datenbremse", "3: like 2 with data limit"},
        {"choice.4", "4: im Kartenprogramm", "4: inside the map program"},
        {"choice.5", "5: wie beta.28", "5: like beta.28"},
        {"choice.6", "Einzelschalter", "Single switches"},
        {"choice.t", "Oben", "Top"},
        {"choice.l", "Links", "Left"},
        {"choice.r", "Rechts", "Right"},
        {"identity.installed", "Radio und Paket", "Radio and package"},
        {"identity.hmi", "Stand der Oberfl\u00e4che", "HMI build"},
        {"identity.skin", "Skin", "Skin"},
        {"status.protection", "Schutzschalter", "Protection switch"},
        {"status.protection.on", "Ausgel\u00f6st - alles ruht", "Tripped - everything rests"},
        {"status.protection.off", "Nicht ausgel\u00f6st", "Not tripped"},
        {"status.guidance", "Pfeil-Daten weitergegeben", "Arrow data passed on"},
        {"status.track", "Titel vom iPhone", "Track from the iPhone"},
        {"status.cover", "Titelbild", "Cover art"},
        {"status.cover.shown", "Wird dem Kombi angeboten", "Offered to the cluster"},
        {"status.cover.file", "Bilddatei da, nicht angeboten", "Picture file there, not offered"},
        {"status.cover.none", "Keine Bilddatei", "No picture file"},
        {"status.failures", "Fehler des Men\u00fcs", "Menu failures"},
        {"service.refresh", "Aktualisieren", "Refresh"},
        {"status.dirty", "Ge\u00e4ndert \u00b7 bitte speichern", "Changed \u00b7 please save"},
        {"error.not_kept", "Gilt nur bis zum Ausschalten des Radios", "Works only until the radio is switched off"},
        {"ui.active_aid", "Kombi", "Cluster"},
        {"ui.aid_after_restart", "", ""},
        {"ui.aid_restart_instructions", "", ""},
        {"ui.apply_failed", "Einstellungen wurden nicht \u00fcbernommen", "Settings were not applied"},
        {"ui.apply_recovery", "", ""},
        {"ui.apply_staged", "", ""},
        {"ui.applying", "", ""},
        {"ui.back", "Zur\u00fcck", "Back"},
        {"ui.checking", "", ""},
        {"ui.discard", "Verwerfen", "Discard changes"},
        {"ui.discard_exit", "Verwerfen und schlie\u00dfen", "Discard and exit"},
        {"ui.edit_again", "Weiter bearbeiten", "Keep editing"},
        {"ui.editing_not_provided", "", ""},
        {"ui.exit_hint", "Die meisten Einstellungen gelten ab dem n\u00e4chsten Anstecken des iPhones.", "Most settings take effect when the iPhone is connected the next time."},
        {"ui.help", "Hilfe", "Help"},
        {"ui.information", "Information", "Information"},
        {"ui.insets_preset_lock", "", ""},
        {"ui.instructions", "Hilfe", "Help"},
        {"ui.no_data", "Keine Daten", "No data"},
        {"ui.no_help", "Hier gibt es keine Hilfe", "No help on this page"},
        {"ui.off", "Aus", "Off"},
        {"ui.on", "An", "On"},
        {"ui.pixels", "px", "px"},
        {"ui.project_credit", "Men\u00fc nach github.com/tetesh/mst2-delphi-mod (Copyright (c) 2026 tetesh)", "Menu based on github.com/tetesh/mst2-delphi-mod (Copyright (c) 2026 tetesh)"},
        {"ui.reboot_manual", "", ""},
        {"ui.reboot_requested", "", ""},
        {"ui.restarting", "", ""},
        {"ui.save", "Speichern", "Save"},
        {"ui.saving", "", ""},
        {"ui.selected", "Gew\u00e4hlt", "Current selection"},
        {"ui.settings", "Einstellungen", "Settings"},
        {"ui.stopping_projection", "", ""},
        {"ui.unsaved", "Nicht gespeicherte \u00c4nderungen", "Unsaved changes"},
    };

    private MenuCatalog() {}

    static String language(String locale) {
        return locale != null && locale.toLowerCase().startsWith("de") ? "de" : "en";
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
        int column = "de".equals(language) ? 1 : 2;
        for (int i = 0; i < TEXT.length; i++) {
            if (TEXT[i][0].equals(key)) {
                return TEXT[i][column];
            }
        }
        return key;
    }
}
