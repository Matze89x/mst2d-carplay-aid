package mst2.eu.menu;

/**
 * The texts of the menu in the further languages of the radio. German, English and Polish are in MenuCatalog; a text that is missing here is shown in English.
 * MADE by tools/menu-languages.cjs from third_party/tetesh-mod-menu/texts - change the text files, not this file.
 * Each language is built only when it is asked for the first time (one method each, so that no method grows too long).
 */
final class MenuLanguages {
    private MenuLanguages() {}

    static final String[] CODES = {"bg", "cs", "da", "el", "es", "et", "fi", "fr", "hr", "hu", "it", "lt", "lv", "nl", "no", "pt", "ro", "ru", "sk", "sl", "sr", "sv", "tr", "uk"};
    static final String[] NAMES = {"\u0411\u044a\u043b\u0433\u0430\u0440\u0441\u043a\u0438", "\u010ce\u0161tina", "Dansk", "\u0395\u03bb\u03bb\u03b7\u03bd\u03b9\u03ba\u03ac", "Espa\u00f1ol", "Eesti", "Suomi", "Fran\u00e7ais", "Hrvatski", "Magyar", "Italiano", "Lietuvi\u0173", "Latvie\u0161u", "Nederlands", "Norsk", "Portugu\u00eas", "Rom\u00e2n\u0103", "\u0420\u0443\u0441\u0441\u043a\u0438\u0439", "Sloven\u010dina", "Sloven\u0161\u010dina", "Srpski", "Svenska", "T\u00fcrk\u00e7e", "\u0423\u043a\u0440\u0430\u0457\u043d\u0441\u044c\u043a\u0430"};
    static final String[] KEYS = {
            "page.media", "page.map", "short.page.map", "page.guidance",
            "short.page.guidance", "short.page.media", "page.keys", "short.page.keys",
            "page.picture", "short.page.picture", "page.status", "short.page.status",
            "short.cluster", "setting.map_view", "short.map_view", "choice.c",
            "choice.m", "setting.night", "short.night", "choice.day",
            "choice.night", "choice.car", "choice.test", "setting.eta",
            "short.eta", "setting.speedlimit", "short.speedlimit", "setting.layout",
            "short.layout", "short.view", "setting.arrows", "short.arrows",
            "setting.text", "short.text", "choice.g", "choice.j",
            "choice.o", "setting.long_text", "short.long_text", "setting.mediascreen",
            "short.mediascreen", "setting.view_key", "short.view_key", "choice.h",
            "choice.d", "setting.zoom", "short.zoom", "setting.direct",
            "short.direct", "setting.fps", "short.fps", "setting.mainscale",
            "short.mainscale", "setting.cluster", "setting.view", "choice.w",
            "choice.k", "choice.v", "choice.z", "choice.s",
            "choice.y", "setting.top", "short.top", "setting.bottom",
            "short.bottom", "choice.n", "choice.u", "choice.x",
            "choice.a", "choice.e", "setting.nowplaying", "short.nowplaying",
            "setting.cover", "short.cover", "setting.language", "short.language",
            "setting.reset", "short.reset", "choice.auto", "choice.t",
            "choice.l", "choice.r", "choice.p", "setting.side",
            "short.side", "identity.installed", "identity.hmi", "identity.skin",
            "status.protection", "status.protection.on", "status.protection.off", "status.guidance",
            "status.track", "status.cover", "status.cover.shown", "status.cover.file",
            "status.cover.none", "status.failures", "service.refresh", "service.logs",
            "logs.saving", "logs.saved", "logs.nocard", "logs.failed",
            "status.dirty", "error.not_kept", "ui.active_aid", "ui.apply_failed",
            "ui.back", "ui.discard", "ui.discard_exit", "ui.edit_again",
            "ui.exit_hint", "ui.help", "ui.information", "ui.instructions",
            "ui.no_data", "ui.no_help", "ui.off", "ui.on",
            "ui.save", "ui.selected", "ui.settings", "ui.unsaved"
    };
    private static final String[][] TABLES = new String[CODES.length][];

    static int index(String code) {
        for (int i = 0; i < CODES.length; i++) if (CODES[i].equals(code)) return i;
        return -1;
    }

    /** The name of a language in that language; null when there are no texts for it here. */
    static String name(String code) {
        int i = index(code);
        return i < 0 ? null : NAMES[i];
    }

    /** The text of a key in a language; null when the language or the key is not here. */
    static synchronized String text(String code, String key) {
        int i = index(code);
        if (i < 0) return null;
        if (TABLES[i] == null) TABLES[i] = table(i);
        for (int k = 0; k < KEYS.length; k++) if (KEYS[k].equals(key)) return k < TABLES[i].length ? TABLES[i][k] : null;
        return null;
    }

    static String[] table(int i) {
        switch (i) {
            case 0: return bg();
            case 1: return cs();
            case 2: return da();
            case 3: return el();
            case 4: return es();
            case 5: return et();
            case 6: return fi();
            case 7: return fr();
            case 8: return hr();
            case 9: return hu();
            case 10: return it();
            case 11: return lt();
            case 12: return lv();
            case 13: return nl();
            case 14: return no();
            case 15: return pt();
            case 16: return ro();
            case 17: return ru();
            case 18: return sk();
            case 19: return sl();
            case 20: return sr();
            case 21: return sv();
            case 22: return tr();
            case 23: return uk();
            default: return new String[0];
        }
    }

    private static String[] bg() {
        return new String[] {
            "\u041c\u0443\u0437\u0438\u043a\u0430", "\u041a\u0430\u0440\u0442\u0430 \u0432 \u0430\u0440\u043c\u0430\u0442\u0443\u0440\u043d\u043e\u0442\u043e \u0442\u0430\u0431\u043b\u043e", "\u0418\u0437\u0433\u043b\u0435\u0434, \u0447\u0430\u0441 \u043d\u0430 \u043f\u0440\u0438\u0441\u0442\u0438\u0433\u0430\u043d\u0435, \u043c\u044f\u0441\u0442\u043e \u043d\u0430 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f\u0442\u0430, \u0438\u0437\u0440\u0435\u0437 \u043d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430", "\u0421\u0442\u0440\u0435\u043b\u043a\u0438 \u0438 \u0442\u0435\u043a\u0441\u0442\u043e\u0432\u0435",
            "\u0421\u0442\u0440\u0435\u043b\u043a\u0438\u0442\u0435 \u043d\u0430 \u0440\u0430\u0434\u0438\u043e\u0442\u043e \u0434\u043e \u043a\u0430\u0440\u0442\u0430\u0442\u0430 \u0438 \u0442\u0435\u0445\u043d\u0438\u044f\u0442 \u0442\u0435\u043a\u0441\u0442", "\u041f\u0435\u0441\u0435\u043d, \u043e\u0431\u043b\u043e\u0436\u043a\u0430, CarPlay \u043d\u0430 \u0435\u043a\u0440\u0430\u043d\u0430 MEDIA", "\u0411\u0443\u0442\u043e\u043d\u0438 \u043d\u0430 \u0432\u043e\u043b\u0430\u043d\u0430", "\u0421\u043c\u044f\u043d\u0430 \u043d\u0430 \u0438\u0437\u0433\u043b\u0435\u0434\u0430 \u043d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430, \u043c\u0430\u0449\u0430\u0431",
            "\u041a\u0430\u0440\u0442\u0438\u043d\u0430 \u0438 \u0441\u043a\u043e\u0440\u043e\u0441\u0442", "\u041f\u044a\u0442 \u043d\u0430 \u043a\u0430\u0440\u0442\u0438\u043d\u0430\u0442\u0430, \u043a\u0430\u0434\u0440\u0438 \u0432 \u0441\u0435\u043a\u0443\u043d\u0434\u0430", "\u0418\u043d\u0444\u043e\u0440\u043c\u0430\u0446\u0438\u044f", "\u0421\u044a\u0441\u0442\u043e\u044f\u043d\u0438\u0435 \u0438 \u0432\u0435\u0440\u0441\u0438\u044f, \u043d\u044f\u043c\u0430 \u043a\u0430\u043a\u0432\u043e \u0434\u0430 \u0441\u0435 \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u0432\u0430",
            "\u0418\u0437\u043a\u043b.: \u043d\u044f\u043c\u0430 \u043a\u0430\u0440\u0442\u0430, \u0441\u0442\u0440\u0435\u043b\u043a\u0438\u0442\u0435 \u0438 \u0442\u0435\u043a\u0441\u0442\u043e\u0432\u0435\u0442\u0435 \u043e\u0441\u0442\u0430\u0432\u0430\u0442. \u0421\u043b\u0435\u0434 \u0442\u043e\u0432\u0430 \u0440\u0430\u0434\u0438\u043e\u0442\u043e \u0441\u0432\u044a\u0440\u0437\u0432\u0430 CarPlay \u043e\u0442\u043d\u043e\u0432\u043e.", "\u0418\u0437\u0433\u043b\u0435\u0434 \u043d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430", "\u0421\u044a\u0449\u043e \u0441 \u0431\u0443\u0442\u043e\u043d\u0430 OK \u043d\u0430 \u0432\u043e\u043b\u0430\u043d\u0430.", "\u0421 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f",
            "\u0421\u0430\u043c\u043e \u043a\u0430\u0440\u0442\u0430", "\u0426\u0432\u0435\u0442\u043e\u0432\u0435 \u043d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430", "\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u043d\u043e: \u043a\u0430\u0442\u043e \u0430\u0432\u0442\u043e\u043c\u043e\u0431\u0438\u043b\u0430 (\u0434\u043d\u0435\u0432\u0435\u043d/\u043d\u043e\u0449\u0435\u043d \u0440\u0435\u0436\u0438\u043c, \u0441\u044a\u0449\u043e \u0432 \u0442\u0443\u043d\u0435\u043b), \u043a\u0430\u0442\u043e \u0444\u0430\u0431\u0440\u0438\u0447\u043d\u0430\u0442\u0430 \u043a\u0430\u0440\u0442\u0430.", "\u0412\u0438\u043d\u0430\u0433\u0438 \u0441\u0432\u0435\u0442\u043b\u0430",
            "\u0412\u0438\u043d\u0430\u0433\u0438 \u0442\u044a\u043c\u043d\u0430", "\u0410\u0432\u0442\u043e\u043c\u043e\u0431\u0438\u043b \u0434\u0438\u0440\u0435\u043a\u0442\u043d\u043e (DSI)", "\u0422\u0435\u0441\u0442 \u043d\u0430 \u0446\u0432\u0435\u0442\u043e\u0432\u0435\u0442\u0435", "\u0427\u0430\u0441 \u043d\u0430 \u043f\u0440\u0438\u0441\u0442\u0438\u0433\u0430\u043d\u0435",
            "\u0421\u0430\u043c\u043e \u0432 \u0438\u0437\u0433\u043b\u0435\u0434\u0430 \u0441 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f.", "\u0417\u043d\u0430\u043a \u0437\u0430 \u043e\u0433\u0440\u0430\u043d\u0438\u0447\u0435\u043d\u0438\u0435 \u043d\u0430 \u0441\u043a\u043e\u0440\u043e\u0441\u0442\u0442\u0430", "\u0420\u0438\u0441\u0443\u0432\u0430 \u0433\u043e \u0442\u0435\u043b\u0435\u0444\u043e\u043d\u044a\u0442, \u0430\u043a\u043e \u043f\u0440\u0438\u043b\u043e\u0436\u0435\u043d\u0438\u0435\u0442\u043e \u043c\u0443 \u0437\u0430 \u043a\u0430\u0440\u0442\u0438 \u043c\u043e\u0436\u0435. \u0417\u0430 \u0430\u0432\u0442\u043e\u043c\u043e\u0431\u0438\u043b\u0438 \u0431\u0435\u0437 \u0440\u0430\u0437\u043f\u043e\u0437\u043d\u0430\u0432\u0430\u043d\u0435 \u043d\u0430 \u0437\u043d\u0430\u0446\u0438.", "\u041c\u044f\u0441\u0442\u043e \u043d\u0430 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f\u0442\u0430",
            "\u0421\u0430\u043c\u043e \u0432 \u0438\u0437\u0433\u043b\u0435\u0434\u0430 \u0441 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f. Waze \u0432\u0438\u043d\u0430\u0433\u0438 \u0433\u0438 \u043f\u043e\u043a\u0430\u0437\u0432\u0430 \u0433\u043e\u0440\u0435.", "\u0421\u043b\u0435\u0434 \u0437\u0430\u043f\u0438\u0441 \u0440\u0430\u0434\u0438\u043e\u0442\u043e \u0441\u0432\u044a\u0440\u0437\u0432\u0430 CarPlay \u043e\u0442\u043d\u043e\u0432\u043e.", "\u0421\u0442\u0440\u0435\u043b\u043a\u0438 \u043d\u0430 \u0440\u0430\u0434\u0438\u043e\u0442\u043e", "\u0421\u0442\u0440\u0435\u043b\u043a\u0430 \u0437\u0430 \u0437\u0430\u0432\u043e\u0439 \u0438 \u0440\u0430\u0437\u0441\u0442\u043e\u044f\u043d\u0438\u0435, \u0441\u044a\u0449\u043e \u0431\u0435\u0437 \u043a\u0430\u0440\u0442\u0430 \u0432 \u0442\u0430\u0431\u043b\u043e\u0442\u043e.",
            "\u0422\u0435\u043a\u0441\u0442 \u0434\u043e \u0441\u0442\u0440\u0435\u043b\u043a\u0430\u0442\u0430", "\u041a\u0430\u043a\u0432\u043e \u043f\u043e\u043a\u0430\u0437\u0432\u0430 \u0440\u0435\u0434\u044a\u0442 \u0434\u043e \u0441\u0442\u0440\u0435\u043b\u043a\u0430\u0442\u0430.", "\u0423\u043a\u0430\u0437\u0430\u043d\u0438\u0435", "\u0421\u043b\u0435\u0434\u0432\u0430\u0449\u0430 \u0443\u043b\u0438\u0446\u0430",
            "\u0422\u0435\u043a\u0443\u0449\u0430 \u0443\u043b\u0438\u0446\u0430", "\u0414\u044a\u043b\u0433\u0438 \u0442\u0435\u043a\u0441\u0442\u043e\u0432\u0435", "\u0420\u0435\u0434\u0443\u0432\u0430\u043d\u0435: \u0442\u0435\u043a\u0441\u0442\u044a\u0442 \u043d\u0430 \u0447\u0430\u0441\u0442\u0438, \u0432\u0441\u044f\u043a\u0430 \u043f\u043e 3 \u0441\u0435\u043a\u0443\u043d\u0434\u0438.", "CarPlay \u043d\u0430 \u0435\u043a\u0440\u0430\u043d\u0430 MEDIA",
            "MEDIA \u0438 USB \u0431\u0435\u0437 \u0444\u043b\u0430\u0448\u043a\u0430 \u043f\u043e\u043a\u0430\u0437\u0432\u0430\u0442 \u043f\u0435\u0441\u0435\u043d\u0442\u0430 \u043e\u0442 iPhone \u0438 \u044f \u0443\u043f\u0440\u0430\u0432\u043b\u044f\u0432\u0430\u0442.", "\u0421\u043c\u044f\u043d\u0430 \u043d\u0430 \u0438\u0437\u0433\u043b\u0435\u0434\u0430 \u0441 OK", "\u041f\u0440\u0435\u0432\u043a\u043b\u044e\u0447\u0432\u0430 \u043c\u0435\u0436\u0434\u0443 \u043a\u0430\u0440\u0442\u0430\u0442\u0430 \u0441 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f \u0438 \u0441\u0430\u043c\u043e \u043a\u0430\u0440\u0442\u0430\u0442\u0430.", "\u0417\u0430\u0434\u044a\u0440\u0436\u0430\u043d\u0435",
            "\u0414\u0432\u043e\u0439\u043d\u043e \u043d\u0430\u0442\u0438\u0441\u043a\u0430\u043d\u0435", "\u041c\u0430\u0449\u0430\u0431 \u043e\u0442 \u0432\u043e\u043b\u0430\u043d\u0430", "\u041c\u0430\u0449\u0430\u0431\u044a\u0442 \u043e\u0442 \u0432\u043e\u043b\u0430\u043d\u0430 \u043c\u0430\u0449\u0430\u0431\u0438\u0440\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430 \u043d\u0430 iPhone. \u0420\u0430\u0431\u043e\u0442\u0438 \u0441 Apple Maps \u0438 Google Maps, \u043d\u0435 \u0441 Waze.", "\u041a\u0430\u0440\u0442\u0438\u043d\u0430 \u0434\u0438\u0440\u0435\u043a\u0442\u043d\u043e, \u0431\u0435\u0437 \u043f\u0440\u0435\u043e\u0431\u0440\u0430\u0437\u0443\u0432\u0430\u043d\u0435",
            "\u041d\u0430\u0439-\u043c\u0430\u043b\u043a\u043e \u043d\u0430\u0442\u043e\u0432\u0430\u0440\u0432\u0430\u043d\u0435 \u0437\u0430 \u0440\u0430\u0434\u0438\u043e\u0442\u043e. \u0412\u0440\u044a\u0449\u0430 \u0441\u0435 \u0441\u0430\u043c\u043e, \u0430\u043a\u043e \u043a\u0430\u0440\u0442\u0438\u043d\u0430\u0442\u0430 \u043f\u0440\u0435\u043a\u044a\u0441\u0432\u0430 \u0442\u0432\u044a\u0440\u0434\u0435 \u0447\u0435\u0441\u0442\u043e.", "\u041a\u0430\u0434\u0440\u0438 \u0432 \u0441\u0435\u043a\u0443\u043d\u0434\u0430", "\u041f\u043e-\u043c\u0430\u043b\u043a\u043e \u043a\u0430\u0434\u0440\u0438 \u0440\u0430\u0437\u0442\u043e\u0432\u0430\u0440\u0432\u0430\u0442 \u0440\u0430\u0434\u0438\u043e\u0442\u043e. \u0421\u043b\u0435\u0434 \u0442\u043e\u0432\u0430 \u0442\u043e \u0441\u0432\u044a\u0440\u0437\u0432\u0430 CarPlay \u043e\u0442\u043d\u043e\u0432\u043e.", "\u0415\u043a\u0440\u0430\u043d \u043d\u0430 \u0440\u0430\u0434\u0438\u043e\u0442\u043e: \u043c\u0430\u0449\u0430\u0431 (%, iOS 26+)",
            "\u0421\u0430\u043c\u043e \u043e\u0442 iOS 26: \u043d\u0430 \u0435\u043a\u0440\u0430\u043d\u0430 \u043d\u0430 \u0440\u0430\u0434\u0438\u043e\u0442\u043e \u0441\u0435 \u043f\u043e\u0431\u0438\u0440\u0430 \u043f\u043e\u0432\u0435\u0447\u0435. \u0421\u043b\u0435\u0434 \u0442\u043e\u0432\u0430 CarPlay \u0441\u0435 \u0441\u0432\u044a\u0440\u0437\u0432\u0430 \u043e\u0442\u043d\u043e\u0432\u043e.", "\u041f\u0440\u0435\u0434\u043b\u0430\u0433\u0430\u043d\u0435 \u043d\u0430 CarPlay \u043d\u0430 \u0442\u0430\u0431\u043b\u043e\u0442\u043e", "\u0418\u0437\u0440\u0435\u0437 \u043d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430", "\u041d\u043e\u0440\u043c\u0430\u043b\u0435\u043d",
            "\u0410\u0432\u0442\u043e\u043c\u043e\u0431\u0438\u043b\u044a\u0442 \u0432 \u0446\u0435\u043d\u0442\u044a\u0440\u0430", "\u041f\u043e\u0432\u0435\u0447\u0435 \u043a\u0430\u0440\u0442\u0430", "\u0412 \u0446\u0435\u043d\u0442\u044a\u0440\u0430, \u043f\u043e\u0432\u0435\u0447\u0435", "\u041f\u043e\u0432\u0435\u0447\u0435 \u043a\u0430\u0440\u0442\u0430 +",
            "\u0412 \u0446\u0435\u043d\u0442\u044a\u0440\u0430, \u043f\u043e\u0432\u0435\u0447\u0435 +", "\u0413\u043e\u0440\u0435\u043d \u0440\u044a\u0431 \u043d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430", "iPhone \u043f\u043e\u0441\u0442\u0430\u0432\u044f \u0437\u043d\u0430\u043a\u0430 \u0438 \u0434\u0430\u043d\u043d\u0438\u0442\u0435 \u043f\u043e\u0434 \u0442\u043e\u0437\u0438 \u0440\u0435\u0434. \u0421\u043b\u0435\u0434 \u0442\u043e\u0432\u0430 CarPlay \u0441\u0435 \u0441\u0432\u044a\u0440\u0437\u0432\u0430 \u043e\u0442\u043d\u043e\u0432\u043e.", "\u0414\u043e\u043b\u0435\u043d \u0440\u044a\u0431 \u043d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430",
            "iPhone \u043e\u0441\u0442\u0430\u0432\u044f \u0442\u043e\u043b\u043a\u043e\u0432\u0430 \u0440\u0435\u0434\u0430 \u0441\u0432\u043e\u0431\u043e\u0434\u043d\u0438 \u0432 \u0434\u043e\u043b\u043d\u0438\u044f \u043a\u0440\u0430\u0439. \u0421\u043b\u0435\u0434 \u0442\u043e\u0432\u0430 CarPlay \u0441\u0435 \u0441\u0432\u044a\u0440\u0437\u0432\u0430 \u043e\u0442\u043d\u043e\u0432\u043e.", "\u041d\u043e\u0440\u043c\u0430\u043b\u0435\u043d", "\u041e\u0431\u044a\u0440\u043d\u0430\u0442", "\u0418\u0437\u043a\u043b.",
            "\u0420\u0435\u0434\u0443\u0432\u0430\u043d\u0435", "\u0415\u0434\u0438\u043d \u0440\u0435\u0434", "\u0417\u0430\u0433\u043b\u0430\u0432\u0438\u0435 \u0438 \u0438\u0437\u043f\u044a\u043b\u043d\u0438\u0442\u0435\u043b \u0432 \u0442\u0430\u0431\u043b\u043e\u0442\u043e", "\u0412\u043c\u0435\u0441\u0442\u043e \u0442\u0435\u043a\u0441\u0442\u0430 Apple CarPlay.",
            "\u041e\u0431\u043b\u043e\u0436\u043a\u0430 \u0432 \u0442\u0430\u0431\u043b\u043e\u0442\u043e", "\u0421\u044a\u043e\u0431\u0449\u0430\u0432\u0430 \u0438\u0437\u0442\u043e\u0447\u043d\u0438\u043a\u0430 \u043d\u0430 \u0442\u0430\u0431\u043b\u043e\u0442\u043e \u043a\u0430\u0442\u043e USB. \u041d\u0443\u0436\u043d\u0438 \u0441\u0430 \u0437\u0430\u0433\u043b\u0430\u0432\u0438\u0435 \u0438 \u0438\u0437\u043f\u044a\u043b\u043d\u0438\u0442\u0435\u043b.", "\u0415\u0437\u0438\u043a / Language", "\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u043d\u043e: \u0435\u0437\u0438\u043a\u044a\u0442 \u043d\u0430 \u0440\u0430\u0434\u0438\u043e\u0442\u043e.",
            "\u041d\u0443\u043b\u0438\u0440\u0430\u043d\u0435 \u043d\u0430 \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438\u0442\u0435", "\u0412\u0440\u044a\u0449\u0430 \u0432\u0441\u0438\u0447\u043a\u0438 \u0440\u0435\u0434\u043e\u0432\u0435 \u043a\u044a\u043c \u0441\u0442\u043e\u0439\u043d\u043e\u0441\u0442\u0438\u0442\u0435 \u043d\u0430 \u043f\u0430\u043a\u0435\u0442\u0430. \u0421\u043b\u0435\u0434 \u0442\u043e\u0432\u0430 \u043d\u0430\u0442\u0438\u0441\u043d\u0435\u0442\u0435 \u0417\u0430\u043f\u0430\u0437\u0438.", "\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u043d\u043e", "\u0413\u043e\u0440\u0435",
            "\u041b\u044f\u0432\u043e", "\u0414\u044f\u0441\u043d\u043e", "\u0426\u0435\u043d\u0442\u044a\u0440", "\u041f\u043e\u043b\u043e\u0436\u0435\u043d\u0438\u0435 \u043d\u0430 \u043f\u043e\u043a\u0430\u0437\u0430\u043d\u0438\u044f\u0442\u0430",
            "\u041a\u044a\u0434\u0435 iPhone \u043f\u043e\u0441\u0442\u0430\u0432\u044f \u043a\u0430\u0440\u0442\u0430\u0442\u0430 \u0437\u0430 \u0437\u0430\u0432\u043e\u0439, \u0447\u0430\u0441\u0430 \u043d\u0430 \u043f\u0440\u0438\u0441\u0442\u0438\u0433\u0430\u043d\u0435 \u0438 \u0437\u043d\u0430\u043a\u0430. \u0421\u043b\u0435\u0434 \u0442\u043e\u0432\u0430 CarPlay \u0441\u0435 \u0441\u0432\u044a\u0440\u0437\u0432\u0430 \u043e\u0442\u043d\u043e\u0432\u043e.", "\u0420\u0430\u0434\u0438\u043e \u0438 \u043f\u0430\u043a\u0435\u0442", "\u0412\u0435\u0440\u0441\u0438\u044f \u043d\u0430 HMI", "Skin",
            "\u0417\u0430\u0449\u0438\u0442\u0435\u043d \u043f\u0440\u0435\u043a\u044a\u0441\u0432\u0430\u0447", "\u0417\u0430\u0434\u0435\u0439\u0441\u0442\u0432\u0430\u043d - \u0432\u0441\u0438\u0447\u043a\u043e \u0435 \u0441\u043f\u0440\u044f\u043d\u043e", "\u041d\u0435 \u0435 \u0437\u0430\u0434\u0435\u0439\u0441\u0442\u0432\u0430\u043d", "\u0414\u0430\u043d\u043d\u0438\u0442\u0435 \u0437\u0430 \u0441\u0442\u0440\u0435\u043b\u043a\u0438\u0442\u0435 \u0441\u0430 \u043f\u0440\u0435\u0434\u0430\u0434\u0435\u043d\u0438",
            "\u041f\u0435\u0441\u0435\u043d \u043e\u0442 iPhone", "\u041e\u0431\u043b\u043e\u0436\u043a\u0430", "\u041f\u0440\u0435\u0434\u043b\u043e\u0436\u0435\u043d\u0430 \u043d\u0430 \u0442\u0430\u0431\u043b\u043e\u0442\u043e", "\u0418\u043c\u0430 \u0444\u0430\u0439\u043b \u0441 \u0438\u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u0438\u0435, \u043d\u0435 \u0435 \u043f\u0440\u0435\u0434\u043b\u043e\u0436\u0435\u043d",
            "\u041d\u044f\u043c\u0430 \u0444\u0430\u0439\u043b \u0441 \u0438\u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u0438\u0435", "\u0413\u0440\u0435\u0448\u043a\u0438 \u0432 \u043c\u0435\u043d\u044e\u0442\u043e", "\u041e\u0431\u043d\u043e\u0432\u044f\u0432\u0430\u043d\u0435", "\u0417\u0430\u043f\u0438\u0441 \u043d\u0430 \u0434\u043d\u0435\u0432\u043d\u0438\u0446\u0438\u0442\u0435 \u043d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430",
            "\u0417\u0430\u043f\u0438\u0441\u0432\u0430\u043d\u0435 \u043d\u0430 \u0434\u043d\u0435\u0432\u043d\u0438\u0446\u0438\u0442\u0435, \u043e\u0441\u0442\u0430\u0432\u0435\u0442\u0435 \u043a\u0430\u0440\u0442\u0430\u0442\u0430 \u0432\u044a\u0442\u0440\u0435.", "\u0417\u0430\u043f\u0438\u0441\u0430\u043d\u043e \u043d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430: logs-from-menu /", "\u041d\u044f\u043c\u0430 \u043d\u0430\u043c\u0435\u0440\u0435\u043d\u0430 \u043a\u0430\u0440\u0442\u0430. \u041f\u043e\u0441\u0442\u0430\u0432\u0435\u0442\u0435 \u043a\u0430\u0440\u0442\u0430\u0442\u0430 \u0438 \u043d\u0430\u0442\u0438\u0441\u043d\u0435\u0442\u0435 \u043e\u0442\u043d\u043e\u0432\u043e.", "\u041d\u0430 \u043a\u0430\u0440\u0442\u0430\u0442\u0430 \u043d\u0435 \u043c\u043e\u0436\u0435 \u0434\u0430 \u0441\u0435 \u043f\u0438\u0448\u0435. \u041e\u0441\u0442\u0430\u0432\u0435\u0442\u0435 \u044f \u0432\u044a\u0442\u0440\u0435 \u0438 \u0440\u0435\u0441\u0442\u0430\u0440\u0442\u0438\u0440\u0430\u0439\u0442\u0435 \u0440\u0430\u0434\u0438\u043e\u0442\u043e.",
            "\u041f\u0440\u043e\u043c\u0435\u043d\u0435\u043d\u043e \u00b7 \u043c\u043e\u043b\u044f, \u0437\u0430\u043f\u0438\u0448\u0435\u0442\u0435", "\u0412\u0430\u0436\u0438 \u0441\u0430\u043c\u043e \u0434\u043e\u043a\u0430\u0442\u043e \u0440\u0430\u0434\u0438\u043e\u0442\u043e \u043d\u0435 \u0431\u044a\u0434\u0435 \u0438\u0437\u043a\u043b\u044e\u0447\u0435\u043d\u043e", "\u0422\u0430\u0431\u043b\u043e", "\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438\u0442\u0435 \u043d\u0435 \u0431\u044f\u0445\u0430 \u043f\u0440\u0438\u043b\u043e\u0436\u0435\u043d\u0438",
            "\u041d\u0430\u0437\u0430\u0434", "\u041e\u0442\u043a\u0430\u0437", "\u041e\u0442\u043a\u0430\u0437 \u0438 \u0438\u0437\u0445\u043e\u0434", "\u041f\u0440\u043e\u0434\u044a\u043b\u0436\u0430\u0432\u0430\u043d\u0435 \u043d\u0430 \u0440\u0435\u0434\u0430\u043a\u0446\u0438\u044f\u0442\u0430",
            "\u0417\u0430\u043f\u0438\u0441\u044a\u0442 \u0437\u0430 \u043c\u043e\u043c\u0435\u043d\u0442 \u0441\u0432\u044a\u0440\u0437\u0432\u0430 CarPlay \u043e\u0442\u043d\u043e\u0432\u043e, \u0430\u043a\u043e \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0430 \u0433\u043e \u0438\u0437\u0438\u0441\u043a\u0432\u0430.", "\u041f\u043e\u043c\u043e\u0449", "\u0418\u043d\u0444\u043e\u0440\u043c\u0430\u0446\u0438\u044f", "\u041f\u043e\u043c\u043e\u0449",
            "\u041d\u044f\u043c\u0430 \u0434\u0430\u043d\u043d\u0438", "\u041d\u044f\u043c\u0430 \u043f\u043e\u043c\u043e\u0449 \u043d\u0430 \u0442\u0430\u0437\u0438 \u0441\u0442\u0440\u0430\u043d\u0438\u0446\u0430", "\u0418\u0437\u043a\u043b.", "\u0412\u043a\u043b.",
            "\u0417\u0430\u043f\u0438\u0441", "\u0422\u0435\u043a\u0443\u0449 \u0438\u0437\u0431\u043e\u0440", "\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438", "\u041d\u0435\u0437\u0430\u043f\u0438\u0441\u0430\u043d\u0438 \u043f\u0440\u043e\u043c\u0435\u043d\u0438"
        };
    }

    private static String[] cs() {
        return new String[] {
            "Hudba", "Mapa v p\u0159\u00edstrojov\u00e9m \u0161t\u00edtu", "Zobrazen\u00ed, \u010das p\u0159\u00edjezdu, um\u00edst\u011bn\u00ed pokyn\u016f, v\u00fd\u0159ez mapy", "\u0160ipky a texty",
            "\u0160ipky r\u00e1dia vedle mapy a jejich text", "Skladba, obal, CarPlay na obrazovce MEDIA", "Tla\u010d\u00edtka na volantu", "Zm\u011bna zobrazen\u00ed mapy, zoom",
            "Obraz a rychlost", "Cesta obrazu, sn\u00edmky za sekundu", "Informace", "Stav a verze, nic k nastaven\u00ed",
            "Vypnuto: \u017e\u00e1dn\u00e1 mapa, \u0161ipky a texty z\u016fst\u00e1vaj\u00ed. R\u00e1dio pot\u00e9 CarPlay znovu p\u0159ipoj\u00ed.", "Zobrazen\u00ed mapy", "Tak\u00e9 tla\u010d\u00edtkem OK na volantu.", "S pokyny",
            "Jen mapa", "Barvy mapy", "Automaticky: jako v\u016fz (denn\u00ed/no\u010dn\u00ed re\u017eim, tak\u00e9 v tunelu), jako tov\u00e1rn\u00ed mapa.", "V\u017edy sv\u011btl\u00e9",
            "V\u017edy tmav\u00e9", "Auto p\u0159\u00edmo (DSI)", "Test barev", "\u010cas p\u0159\u00edjezdu",
            "Jen v zobrazen\u00ed s pokyny.", "Zna\u010dka rychlostn\u00edho limitu", "Kresl\u00ed ji telefon, pokud to jeho mapy um\u00ed. Pro vozy bez rozpozn\u00e1v\u00e1n\u00ed zna\u010dek.", "Um\u00edst\u011bn\u00ed pokyn\u016f",
            "Jen v zobrazen\u00ed s pokyny. Waze je v\u017edy ukazuje naho\u0159e.", "R\u00e1dio po ulo\u017een\u00ed CarPlay znovu p\u0159ipoj\u00ed.", "\u0160ipky r\u00e1dia", "\u0160ipka odbo\u010den\u00ed a vzd\u00e1lenost, i bez mapy ve \u0161t\u00edtu.",
            "Text u \u0161ipky", "Co \u0159\u00edk\u00e1 \u0159\u00e1dek vedle \u0161ipky.", "Pokyn", "Dal\u0161\u00ed ulice",
            "Aktu\u00e1ln\u00ed ulice", "Dlouh\u00e9 texty", "St\u0159\u00eddav\u011b: text po \u010d\u00e1stech, ka\u017ed\u00e1 3 sekundy.", "CarPlay na obrazovce MEDIA",
            "MEDIA a USB bez flash disku ukazuj\u00ed skladbu z iPhonu a ovl\u00e1daj\u00ed ji.", "Zm\u011bna zobrazen\u00ed tla\u010d\u00edtkem OK", "P\u0159ep\u00edn\u00e1 mezi mapou s pokyny a samotnou mapou.", "Podr\u017eet",
            "Stisknout dvakr\u00e1t", "Zoom mapy z volantu", "Zoom z volantu p\u0159ibli\u017euje mapu iPhonu. Funguje s Apple Mapami a Google Maps, ne s Waze.", "Obraz p\u0159\u00edmo, bez p\u0159evodu",
            "Nejmen\u0161\u00ed z\u00e1t\u011b\u017e r\u00e1dia. Vr\u00e1t\u00ed se samo, kdy\u017e se obraz p\u0159\u00edli\u0161 \u010dasto p\u0159eru\u0161\u00ed.", "Sn\u00edmky za sekundu", "M\u00e9n\u011b sn\u00edmk\u016f r\u00e1diu ulev\u00ed. Pot\u00e9 CarPlay znovu p\u0159ipoj\u00ed.", "Obrazovka r\u00e1dia: m\u011b\u0159\u00edtko (%, iOS 26+)",
            "Jen od iOS 26: na obrazovku r\u00e1dia se vejde v\u00edce. Pot\u00e9 se CarPlay znovu p\u0159ipoj\u00ed.", "Nab\u00eddnout CarPlay \u0161t\u00edtu", "V\u00fd\u0159ez mapy", "Norm\u00e1ln\u00ed",
            "V\u016fz uprost\u0159ed", "V\u00edce mapy", "Uprost\u0159ed, v\u00edce", "V\u00edce mapy +",
            "Uprost\u0159ed, v\u00edce +", "Horn\u00ed okraj mapy", "iPhone um\u00edst\u00ed zna\u010dku a \u00fadaje pod tento \u0159\u00e1dek. CarPlay se pot\u00e9 znovu p\u0159ipoj\u00ed.", "Doln\u00ed okraj mapy",
            "iPhone ponech\u00e1 dole tolik \u0159\u00e1dk\u016f voln\u00fdch. CarPlay se pot\u00e9 znovu p\u0159ipoj\u00ed.", "Norm\u00e1ln\u00ed", "Obr\u00e1cen\u011b", "Vypnuto",
            "St\u0159\u00eddav\u011b", "Jeden \u0159\u00e1dek", "N\u00e1zev a interpret ve \u0161t\u00edtu", "M\u00edsto textu Apple CarPlay.",
            "Obal ve \u0161t\u00edtu", "Hl\u00e1s\u00ed \u0161t\u00edtu zdroj jako USB. Pot\u0159ebuje n\u00e1zev a interpreta.", "Jazyk / Language", "Automaticky: jazyk r\u00e1dia.",
            "Obnovit nastaven\u00ed", "Vr\u00e1t\u00ed v\u0161echny \u0159\u00e1dky na hodnoty bal\u00ed\u010dku. Pot\u00e9 stiskn\u011bte Ulo\u017eit.", "Automaticky", "Naho\u0159e",
            "Vlevo", "Vpravo", "Uprost\u0159ed", "Poloha \u00fadaj\u016f",
            "Kam iPhone um\u00edst\u00ed kartu odbo\u010den\u00ed, \u010das p\u0159\u00edjezdu a zna\u010dku. Pot\u00e9 se CarPlay znovu p\u0159ipoj\u00ed.", "R\u00e1dio a bal\u00ed\u010dek", "Verze HMI", "Skin",
            "Ochrann\u00fd sp\u00edna\u010d", "Vybaven - v\u0161e je v klidu", "Nevybaven", "Data \u0161ipek p\u0159ed\u00e1na",
            "Skladba z iPhonu", "Obal", "Nab\u00eddnut \u0161t\u00edtu", "Soubor obr\u00e1zku je, nenab\u00eddnut",
            "\u017d\u00e1dn\u00fd soubor obr\u00e1zku", "Chyby menu", "Obnovit", "Ulo\u017eit protokoly na kartu",
            "Ukl\u00e1d\u00e1n\u00ed protokol\u016f, nechte kartu zasunutou.", "Ulo\u017eeno na kart\u011b: logs-from-menu /", "Karta nenalezena. Vlo\u017ete kartu a stiskn\u011bte znovu.", "Na kartu nelze zapisovat. Nechte ji zasunutou a restartujte r\u00e1dio.",
            "Zm\u011bn\u011bno \u00b7 ulo\u017ete pros\u00edm", "Plat\u00ed jen do vypnut\u00ed r\u00e1dia", "\u0160t\u00edt", "Nastaven\u00ed nebylo pou\u017eito",
            "Zp\u011bt", "Zahodit", "Zahodit a ukon\u010dit", "Pokra\u010dovat v \u00faprav\u00e1ch",
            "Ulo\u017een\u00ed na okam\u017eik znovu p\u0159ipoj\u00ed CarPlay, pokud to nastaven\u00ed vy\u017eaduje.", "N\u00e1pov\u011bda", "Informace", "N\u00e1pov\u011bda",
            "\u017d\u00e1dn\u00e1 data", "Na t\u00e9to str\u00e1nce nen\u00ed n\u00e1pov\u011bda", "Vypnuto", "Zapnuto",
            "Ulo\u017eit", "Aktu\u00e1ln\u00ed v\u00fdb\u011br", "Nastaven\u00ed", "Neulo\u017een\u00e9 zm\u011bny"
        };
    }

    private static String[] da() {
        return new String[] {
            "Musik", "Kort i instrumentpanelet", "Visning, ankomsttid, anvisningernes placering, kortudsnit", "Pile og tekster",
            "Radioens pile ved siden af kortet og deres tekst", "Nummer, cover, CarPlay p\u00e5 MEDIA-sk\u00e6rmen", "Ratknapper", "Skift kortvisning, zoom",
            "Billede og hastighed", "Billedets vej, billeder pr. sekund", "Information", "Tilstand og version, intet at indstille",
            "Fra: intet kort, pile og tekster bliver. Radioen forbinder CarPlay igen bagefter.", "Kortvisning", "Ogs\u00e5 med OK-knappen p\u00e5 rattet.", "Med anvisninger",
            "Kun kort", "Kortets farver", "Automatisk: som bilen (dag/nat-design, ogs\u00e5 i tunnel), som fabrikskortet.", "Altid lys",
            "Altid m\u00f8rk", "Bil direkte (DSI)", "Farvetest", "Ankomsttid",
            "Kun i visningen med anvisninger.", "Hastighedsskilt", "Tegnes af telefonen, hvis kortappen kan. Til biler uden skiltegenkendelse.", "Anvisningernes placering",
            "Kun i visningen med anvisninger. Waze viser dem altid \u00f8verst.", "Radioen forbinder CarPlay igen efter Gem.", "Radioens pile", "Svingpil og afstand, ogs\u00e5 uden kortet i panelet.",
            "Tekst ved pilen", "Hvad linjen ved siden af pilen viser.", "Anvisning", "N\u00e6ste gade",
            "Aktuel gade", "Lange tekster", "Skiftevis: teksten i dele, 3 sekunder hver.", "CarPlay p\u00e5 MEDIA-sk\u00e6rmen",
            "MEDIA og USB uden stik viser iPhonens nummer og styrer det.", "Skift visning med OK", "Skifter mellem kortet med anvisninger og kun kortet.", "Hold",
            "Tryk to gange", "Kortzoom fra rattet", "Zoom fra rattet zoomer iPhonens kort. Virker med Apple Kort og Google Maps, ikke med Waze.", "Billede direkte, uden omdannelse",
            "Mindst belastning for radioen. G\u00e5r selv tilbage, hvis billedet afbrydes for ofte.", "Billeder pr. sekund", "F\u00e6rre billeder aflaster radioen. Den forbinder CarPlay igen bagefter.", "Radioens sk\u00e6rm: skalering (%, iOS 26+)",
            "Kun fra iOS 26: der er plads til mere p\u00e5 radioens sk\u00e6rm. Derefter forbinder CarPlay igen.", "Tilbyd CarPlay til panelet", "Kortudsnit", "Normal",
            "Bilen i midten", "Mere kort", "Midten, mere", "Mere kort +",
            "Midten, mere +", "Kortets \u00f8verste kant", "iPhone placerer skilt og oplysninger under denne linje. CarPlay forbinder derefter igen.", "Kortets nederste kant",
            "iPhone holder s\u00e5 mange linjer fri forneden. CarPlay forbinder derefter igen.", "Normal", "Omvendt", "Fra",
            "Skiftevis", "\u00c9n linje", "Titel og kunstner i panelet", "I stedet for teksten Apple CarPlay.",
            "Cover i panelet", "Melder kilden til panelet som USB. Kr\u00e6ver titel og kunstner.", "Sprog / Language", "Automatisk: radioens sprog.",
            "Nulstil indstillinger", "S\u00e6tter alle linjer tilbage til pakkens v\u00e6rdier. Tryk derefter p\u00e5 Gem.", "Automatisk", "\u00d8verst",
            "Venstre", "H\u00f8jre", "Midten", "Visningernes placering",
            "Hvor iPhone placerer svingkortet, ankomsttiden og skiltet. Derefter forbinder CarPlay igen.", "Radio og pakke", "HMI-version", "Skin",
            "Beskyttelsesafbryder", "Udl\u00f8st - alt hviler", "Ikke udl\u00f8st", "Piledata givet videre",
            "Nummer fra iPhone", "Cover", "Tilbudt til panelet", "Billedfil findes, ikke tilbudt",
            "Ingen billedfil", "Menufejl", "Opdater", "Gem logfiler p\u00e5 kortet",
            "Gemmer logfilerne, lad kortet sidde.", "Gemt p\u00e5 kortet: logs-from-menu /", "Intet kort fundet. S\u00e6t kortet i, og tryk igen.", "Kortet kan ikke skrives. Lad det sidde, og genstart radioen.",
            "\u00c6ndret \u00b7 gem venligst", "Virker kun, indtil radioen slukkes", "Panel", "Indstillingerne blev ikke anvendt",
            "Tilbage", "Kass\u00e9r", "Kass\u00e9r og afslut", "Rediger videre",
            "Gem forbinder CarPlay igen et \u00f8jeblik, hvis en indstilling kr\u00e6ver det.", "Hj\u00e6lp", "Information", "Hj\u00e6lp",
            "Ingen data", "Ingen hj\u00e6lp p\u00e5 denne side", "Fra", "Til",
            "Gem", "Aktuelt valg", "Indstillinger", "Ikke gemte \u00e6ndringer"
        };
    }

    private static String[] el() {
        return new String[] {
            "\u039c\u03bf\u03c5\u03c3\u03b9\u03ba\u03ae", "\u03a7\u03ac\u03c1\u03c4\u03b7\u03c2 \u03c3\u03c4\u03bf\u03bd \u03c0\u03af\u03bd\u03b1\u03ba\u03b1 \u03bf\u03c1\u03b3\u03ac\u03bd\u03c9\u03bd", "\u03a0\u03c1\u03bf\u03b2\u03bf\u03bb\u03ae, \u03ce\u03c1\u03b1 \u03ac\u03c6\u03b9\u03be\u03b7\u03c2, \u03b8\u03ad\u03c3\u03b7 \u03bf\u03b4\u03b7\u03b3\u03b9\u03ce\u03bd, \u03c4\u03bc\u03ae\u03bc\u03b1 \u03c7\u03ac\u03c1\u03c4\u03b7", "\u0392\u03ad\u03bb\u03b7 \u03ba\u03b1\u03b9 \u03ba\u03b5\u03af\u03bc\u03b5\u03bd\u03b1",
            "\u03a4\u03b1 \u03b2\u03ad\u03bb\u03b7 \u03c4\u03bf\u03c5 \u03c1\u03b1\u03b4\u03b9\u03bf\u03c6\u03ce\u03bd\u03bf\u03c5 \u03b4\u03af\u03c0\u03bb\u03b1 \u03c3\u03c4\u03bf\u03bd \u03c7\u03ac\u03c1\u03c4\u03b7 \u03ba\u03b1\u03b9 \u03c4\u03bf \u03ba\u03b5\u03af\u03bc\u03b5\u03bd\u03cc \u03c4\u03bf\u03c5\u03c2", "\u039a\u03bf\u03bc\u03bc\u03ac\u03c4\u03b9, \u03b5\u03be\u03ce\u03c6\u03c5\u03bb\u03bb\u03bf, CarPlay \u03c3\u03c4\u03b7\u03bd \u03bf\u03b8\u03cc\u03bd\u03b7 MEDIA", "\u03a0\u03bb\u03ae\u03ba\u03c4\u03c1\u03b1 \u03c4\u03b9\u03bc\u03bf\u03bd\u03b9\u03bf\u03cd", "\u0391\u03bb\u03bb\u03b1\u03b3\u03ae \u03c0\u03c1\u03bf\u03b2\u03bf\u03bb\u03ae\u03c2 \u03c7\u03ac\u03c1\u03c4\u03b7, \u03b6\u03bf\u03c5\u03bc",
            "\u0395\u03b9\u03ba\u03cc\u03bd\u03b1 \u03ba\u03b1\u03b9 \u03c4\u03b1\u03c7\u03cd\u03c4\u03b7\u03c4\u03b1", "\u0394\u03b9\u03b1\u03b4\u03c1\u03bf\u03bc\u03ae \u03b5\u03b9\u03ba\u03cc\u03bd\u03b1\u03c2, \u03b5\u03b9\u03ba\u03cc\u03bd\u03b5\u03c2 \u03b1\u03bd\u03ac \u03b4\u03b5\u03c5\u03c4\u03b5\u03c1\u03cc\u03bb\u03b5\u03c0\u03c4\u03bf", "\u03a0\u03bb\u03b7\u03c1\u03bf\u03c6\u03bf\u03c1\u03af\u03b5\u03c2", "\u039a\u03b1\u03c4\u03ac\u03c3\u03c4\u03b1\u03c3\u03b7 \u03ba\u03b1\u03b9 \u03ad\u03ba\u03b4\u03bf\u03c3\u03b7, \u03c4\u03af\u03c0\u03bf\u03c4\u03b1 \u03b3\u03b9\u03b1 \u03c1\u03cd\u03b8\u03bc\u03b9\u03c3\u03b7",
            "\u0391\u03bd\u03b5\u03bd\u03b5\u03c1\u03b3\u03cc: \u03c7\u03c9\u03c1\u03af\u03c2 \u03c7\u03ac\u03c1\u03c4\u03b7, \u03c4\u03b1 \u03b2\u03ad\u03bb\u03b7 \u03ba\u03b1\u03b9 \u03c4\u03b1 \u03ba\u03b5\u03af\u03bc\u03b5\u03bd\u03b1 \u03bc\u03ad\u03bd\u03bf\u03c5\u03bd. \u03a4\u03bf \u03c1\u03b1\u03b4\u03b9\u03cc\u03c6\u03c9\u03bd\u03bf \u03c3\u03c5\u03bd\u03b4\u03ad\u03b5\u03b9 \u03be\u03b1\u03bd\u03ac \u03c4\u03bf CarPlay \u03bc\u03b5\u03c4\u03ac.", "\u03a0\u03c1\u03bf\u03b2\u03bf\u03bb\u03ae \u03c7\u03ac\u03c1\u03c4\u03b7", "\u039a\u03b1\u03b9 \u03bc\u03b5 \u03c4\u03bf \u03c0\u03bb\u03ae\u03ba\u03c4\u03c1\u03bf OK \u03c4\u03bf\u03c5 \u03c4\u03b9\u03bc\u03bf\u03bd\u03b9\u03bf\u03cd.", "\u039c\u03b5 \u03bf\u03b4\u03b7\u03b3\u03af\u03b5\u03c2",
            "\u039c\u03cc\u03bd\u03bf \u03c7\u03ac\u03c1\u03c4\u03b7\u03c2", "\u03a7\u03c1\u03ce\u03bc\u03b1\u03c4\u03b1 \u03c7\u03ac\u03c1\u03c4\u03b7", "\u0391\u03c5\u03c4\u03cc\u03bc\u03b1\u03c4\u03b1: \u03cc\u03c0\u03c9\u03c2 \u03c4\u03bf \u03b1\u03c5\u03c4\u03bf\u03ba\u03af\u03bd\u03b7\u03c4\u03bf (\u03b7\u03bc\u03ad\u03c1\u03b1/\u03bd\u03cd\u03c7\u03c4\u03b1, \u03ba\u03b1\u03b9 \u03c3\u03b5 \u03c4\u03bf\u03cd\u03bd\u03b5\u03bb), \u03cc\u03c0\u03c9\u03c2 \u03bf \u03b5\u03c1\u03b3\u03bf\u03c3\u03c4\u03b1\u03c3\u03b9\u03b1\u03ba\u03cc\u03c2 \u03c7\u03ac\u03c1\u03c4\u03b7\u03c2.", "\u03a0\u03ac\u03bd\u03c4\u03b1 \u03c6\u03c9\u03c4\u03b5\u03b9\u03bd\u03cc",
            "\u03a0\u03ac\u03bd\u03c4\u03b1 \u03c3\u03ba\u03bf\u03cd\u03c1\u03bf", "\u0391\u03c5\u03c4\u03bf\u03ba\u03af\u03bd\u03b7\u03c4\u03bf \u03b1\u03c0\u03b5\u03c5\u03b8\u03b5\u03af\u03b1\u03c2 (DSI)", "\u0394\u03bf\u03ba\u03b9\u03bc\u03ae \u03c7\u03c1\u03c9\u03bc\u03ac\u03c4\u03c9\u03bd", "\u038f\u03c1\u03b1 \u03ac\u03c6\u03b9\u03be\u03b7\u03c2",
            "\u039c\u03cc\u03bd\u03bf \u03c3\u03c4\u03b7\u03bd \u03c0\u03c1\u03bf\u03b2\u03bf\u03bb\u03ae \u03bc\u03b5 \u03bf\u03b4\u03b7\u03b3\u03af\u03b5\u03c2.", "\u03a0\u03b9\u03bd\u03b1\u03ba\u03af\u03b4\u03b1 \u03bf\u03c1\u03af\u03bf\u03c5 \u03c4\u03b1\u03c7\u03cd\u03c4\u03b7\u03c4\u03b1\u03c2", "\u03a4\u03b7 \u03c3\u03c7\u03b5\u03b4\u03b9\u03ac\u03b6\u03b5\u03b9 \u03c4\u03bf \u03c4\u03b7\u03bb\u03ad\u03c6\u03c9\u03bd\u03bf \u03b1\u03bd \u03c4\u03bf \u03bc\u03c0\u03bf\u03c1\u03b5\u03af \u03b7 \u03b5\u03c6\u03b1\u03c1\u03bc\u03bf\u03b3\u03ae \u03c7\u03b1\u03c1\u03c4\u03ce\u03bd. \u0393\u03b9\u03b1 \u03b1\u03c5\u03c4\u03bf\u03ba\u03af\u03bd\u03b7\u03c4\u03b1 \u03c7\u03c9\u03c1\u03af\u03c2 \u03b1\u03bd\u03b1\u03b3\u03bd\u03ce\u03c1\u03b9\u03c3\u03b7 \u03c3\u03b7\u03bc\u03ac\u03c4\u03c9\u03bd.", "\u0398\u03ad\u03c3\u03b7 \u03bf\u03b4\u03b7\u03b3\u03b9\u03ce\u03bd",
            "\u039c\u03cc\u03bd\u03bf \u03c3\u03c4\u03b7\u03bd \u03c0\u03c1\u03bf\u03b2\u03bf\u03bb\u03ae \u03bc\u03b5 \u03bf\u03b4\u03b7\u03b3\u03af\u03b5\u03c2. \u03a4\u03bf Waze \u03c4\u03b9\u03c2 \u03b4\u03b5\u03af\u03c7\u03bd\u03b5\u03b9 \u03c0\u03ac\u03bd\u03c4\u03b1 \u03b5\u03c0\u03ac\u03bd\u03c9.", "\u03a4\u03bf \u03c1\u03b1\u03b4\u03b9\u03cc\u03c6\u03c9\u03bd\u03bf \u03c3\u03c5\u03bd\u03b4\u03ad\u03b5\u03b9 \u03be\u03b1\u03bd\u03ac \u03c4\u03bf CarPlay \u03bc\u03b5\u03c4\u03ac \u03c4\u03b7\u03bd \u03b1\u03c0\u03bf\u03b8\u03ae\u03ba\u03b5\u03c5\u03c3\u03b7.", "\u0392\u03ad\u03bb\u03b7 \u03c4\u03bf\u03c5 \u03c1\u03b1\u03b4\u03b9\u03bf\u03c6\u03ce\u03bd\u03bf\u03c5", "\u0392\u03ad\u03bb\u03bf\u03c2 \u03c3\u03c4\u03c1\u03bf\u03c6\u03ae\u03c2 \u03ba\u03b1\u03b9 \u03b1\u03c0\u03cc\u03c3\u03c4\u03b1\u03c3\u03b7, \u03ba\u03b1\u03b9 \u03c7\u03c9\u03c1\u03af\u03c2 \u03c7\u03ac\u03c1\u03c4\u03b7 \u03c3\u03c4\u03bf\u03bd \u03c0\u03af\u03bd\u03b1\u03ba\u03b1.",
            "\u039a\u03b5\u03af\u03bc\u03b5\u03bd\u03bf \u03c4\u03bf\u03c5 \u03b2\u03ad\u03bb\u03bf\u03c5\u03c2", "\u03a4\u03b9 \u03bb\u03ad\u03b5\u03b9 \u03b7 \u03b3\u03c1\u03b1\u03bc\u03bc\u03ae \u03b4\u03af\u03c0\u03bb\u03b1 \u03c3\u03c4\u03bf \u03b2\u03ad\u03bb\u03bf\u03c2.", "\u039f\u03b4\u03b7\u03b3\u03af\u03b1", "\u0395\u03c0\u03cc\u03bc\u03b5\u03bd\u03b7 \u03bf\u03b4\u03cc\u03c2",
            "\u03a4\u03c1\u03ad\u03c7\u03bf\u03c5\u03c3\u03b1 \u03bf\u03b4\u03cc\u03c2", "\u039c\u03b5\u03b3\u03ac\u03bb\u03b1 \u03ba\u03b5\u03af\u03bc\u03b5\u03bd\u03b1", "\u0395\u03bd\u03b1\u03bb\u03bb\u03ac\u03be: \u03c4\u03bf \u03ba\u03b5\u03af\u03bc\u03b5\u03bd\u03bf \u03c3\u03b5 \u03bc\u03ad\u03c1\u03b7, 3 \u03b4\u03b5\u03c5\u03c4\u03b5\u03c1\u03cc\u03bb\u03b5\u03c0\u03c4\u03b1 \u03c4\u03bf \u03ba\u03b1\u03b8\u03ad\u03bd\u03b1.", "CarPlay \u03c3\u03c4\u03b7\u03bd \u03bf\u03b8\u03cc\u03bd\u03b7 MEDIA",
            "\u03a4\u03b1 MEDIA \u03ba\u03b1\u03b9 USB \u03c7\u03c9\u03c1\u03af\u03c2 \u03c3\u03c4\u03b9\u03ba \u03b4\u03b5\u03af\u03c7\u03bd\u03bf\u03c5\u03bd \u03c4\u03bf \u03ba\u03bf\u03bc\u03bc\u03ac\u03c4\u03b9 \u03c4\u03bf\u03c5 iPhone \u03ba\u03b1\u03b9 \u03c4\u03bf \u03b5\u03bb\u03ad\u03b3\u03c7\u03bf\u03c5\u03bd.", "\u0391\u03bb\u03bb\u03b1\u03b3\u03ae \u03c0\u03c1\u03bf\u03b2\u03bf\u03bb\u03ae\u03c2 \u03bc\u03b5 OK", "\u0395\u03bd\u03b1\u03bb\u03bb\u03ac\u03c3\u03c3\u03b5\u03b9 \u03c4\u03bf\u03bd \u03c7\u03ac\u03c1\u03c4\u03b7 \u03bc\u03b5 \u03bf\u03b4\u03b7\u03b3\u03af\u03b5\u03c2 \u03ba\u03b1\u03b9 \u03bc\u03cc\u03bd\u03bf \u03c4\u03bf\u03bd \u03c7\u03ac\u03c1\u03c4\u03b7.", "\u039a\u03c1\u03ac\u03c4\u03b7\u03bc\u03b1",
            "\u0394\u03b9\u03c0\u03bb\u03cc \u03c0\u03ac\u03c4\u03b7\u03bc\u03b1", "\u0396\u03bf\u03c5\u03bc \u03c7\u03ac\u03c1\u03c4\u03b7 \u03b1\u03c0\u03cc \u03c4\u03bf \u03c4\u03b9\u03bc\u03cc\u03bd\u03b9", "\u03a4\u03bf \u03b6\u03bf\u03c5\u03bc \u03b1\u03c0\u03cc \u03c4\u03bf \u03c4\u03b9\u03bc\u03cc\u03bd\u03b9 \u03ba\u03ac\u03bd\u03b5\u03b9 \u03b6\u03bf\u03c5\u03bc \u03c3\u03c4\u03bf\u03bd \u03c7\u03ac\u03c1\u03c4\u03b7 \u03c4\u03bf\u03c5 iPhone. \u039b\u03b5\u03b9\u03c4\u03bf\u03c5\u03c1\u03b3\u03b5\u03af \u03bc\u03b5 Apple Maps \u03ba\u03b1\u03b9 Google Maps, \u03cc\u03c7\u03b9 \u03bc\u03b5 Waze.", "\u0395\u03b9\u03ba\u03cc\u03bd\u03b1 \u03b1\u03c0\u03b5\u03c5\u03b8\u03b5\u03af\u03b1\u03c2, \u03c7\u03c9\u03c1\u03af\u03c2 \u03bc\u03b5\u03c4\u03b1\u03c4\u03c1\u03bf\u03c0\u03ae",
            "\u0395\u03bb\u03ac\u03c7\u03b9\u03c3\u03c4\u03bf \u03c6\u03bf\u03c1\u03c4\u03af\u03bf \u03b3\u03b9\u03b1 \u03c4\u03bf \u03c1\u03b1\u03b4\u03b9\u03cc\u03c6\u03c9\u03bd\u03bf. \u0395\u03c0\u03b9\u03c3\u03c4\u03c1\u03ad\u03c6\u03b5\u03b9 \u03bc\u03cc\u03bd\u03bf \u03c4\u03bf\u03c5 \u03b1\u03bd \u03b7 \u03b5\u03b9\u03ba\u03cc\u03bd\u03b1 \u03b4\u03b9\u03b1\u03ba\u03cc\u03c0\u03c4\u03b5\u03c4\u03b1\u03b9 \u03c0\u03bf\u03bb\u03cd \u03c3\u03c5\u03c7\u03bd\u03ac.", "\u0395\u03b9\u03ba\u03cc\u03bd\u03b5\u03c2 \u03b1\u03bd\u03ac \u03b4\u03b5\u03c5\u03c4\u03b5\u03c1\u03cc\u03bb\u03b5\u03c0\u03c4\u03bf", "\u039b\u03b9\u03b3\u03cc\u03c4\u03b5\u03c1\u03b5\u03c2 \u03b5\u03b9\u03ba\u03cc\u03bd\u03b5\u03c2 \u03b5\u03bb\u03b1\u03c6\u03c1\u03cd\u03bd\u03bf\u03c5\u03bd \u03c4\u03bf \u03c1\u03b1\u03b4\u03b9\u03cc\u03c6\u03c9\u03bd\u03bf. \u039c\u03b5\u03c4\u03ac \u03c3\u03c5\u03bd\u03b4\u03ad\u03b5\u03b9 \u03be\u03b1\u03bd\u03ac \u03c4\u03bf CarPlay.", "\u039f\u03b8\u03cc\u03bd\u03b7 \u03c1\u03b1\u03b4\u03b9\u03bf\u03c6\u03ce\u03bd\u03bf\u03c5: \u03ba\u03bb\u03af\u03bc\u03b1\u03ba\u03b1 (%, iOS 26+)",
            "\u039c\u03cc\u03bd\u03bf \u03b1\u03c0\u03cc iOS 26: \u03c7\u03c9\u03c1\u03bf\u03cd\u03bd \u03c0\u03b5\u03c1\u03b9\u03c3\u03c3\u03cc\u03c4\u03b5\u03c1\u03b1 \u03c3\u03c4\u03b7\u03bd \u03bf\u03b8\u03cc\u03bd\u03b7 \u03c4\u03bf\u03c5 \u03c1\u03b1\u03b4\u03b9\u03bf\u03c6\u03ce\u03bd\u03bf\u03c5. \u039c\u03b5\u03c4\u03ac \u03c4\u03bf CarPlay \u03c3\u03c5\u03bd\u03b4\u03ad\u03b5\u03c4\u03b1\u03b9 \u03be\u03b1\u03bd\u03ac.", "\u03a0\u03c1\u03bf\u03c3\u03c6\u03bf\u03c1\u03ac CarPlay \u03c3\u03c4\u03bf\u03bd \u03c0\u03af\u03bd\u03b1\u03ba\u03b1 \u03bf\u03c1\u03b3\u03ac\u03bd\u03c9\u03bd", "\u03a4\u03bc\u03ae\u03bc\u03b1 \u03c7\u03ac\u03c1\u03c4\u03b7", "\u039a\u03b1\u03bd\u03bf\u03bd\u03b9\u03ba\u03cc",
            "\u038c\u03c7\u03b7\u03bc\u03b1 \u03c3\u03c4\u03bf \u03ba\u03ad\u03bd\u03c4\u03c1\u03bf", "\u03a0\u03b5\u03c1\u03b9\u03c3\u03c3\u03cc\u03c4\u03b5\u03c1\u03bf\u03c2 \u03c7\u03ac\u03c1\u03c4\u03b7\u03c2", "\u039a\u03ad\u03bd\u03c4\u03c1\u03bf, \u03c0\u03b5\u03c1\u03b9\u03c3\u03c3\u03cc\u03c4\u03b5\u03c1\u03bf", "\u03a0\u03b5\u03c1\u03b9\u03c3\u03c3\u03cc\u03c4\u03b5\u03c1\u03bf\u03c2 \u03c7\u03ac\u03c1\u03c4\u03b7\u03c2 +",
            "\u039a\u03ad\u03bd\u03c4\u03c1\u03bf, \u03c0\u03b5\u03c1\u03b9\u03c3\u03c3\u03cc\u03c4\u03b5\u03c1\u03bf +", "\u03a0\u03ac\u03bd\u03c9 \u03ac\u03ba\u03c1\u03bf \u03c4\u03bf\u03c5 \u03c7\u03ac\u03c1\u03c4\u03b7", "\u03a4\u03bf iPhone \u03c4\u03bf\u03c0\u03bf\u03b8\u03b5\u03c4\u03b5\u03af \u03c4\u03bf \u03c3\u03ae\u03bc\u03b1 \u03ba\u03b1\u03b9 \u03c4\u03b9\u03c2 \u03b5\u03bd\u03b4\u03b5\u03af\u03be\u03b5\u03b9\u03c2 \u03ba\u03ac\u03c4\u03c9 \u03b1\u03c0\u03cc \u03b1\u03c5\u03c4\u03ae \u03c4\u03b7 \u03b3\u03c1\u03b1\u03bc\u03bc\u03ae. \u03a4\u03bf CarPlay \u03b5\u03c0\u03b1\u03bd\u03b1\u03c3\u03c5\u03bd\u03b4\u03ad\u03b5\u03c4\u03b1\u03b9 \u03bc\u03b5\u03c4\u03ac.", "\u039a\u03ac\u03c4\u03c9 \u03ac\u03ba\u03c1\u03bf \u03c4\u03bf\u03c5 \u03c7\u03ac\u03c1\u03c4\u03b7",
            "\u03a4\u03bf iPhone \u03b1\u03c6\u03ae\u03bd\u03b5\u03b9 \u03c4\u03cc\u03c3\u03b5\u03c2 \u03b3\u03c1\u03b1\u03bc\u03bc\u03ad\u03c2 \u03b5\u03bb\u03b5\u03cd\u03b8\u03b5\u03c1\u03b5\u03c2 \u03c3\u03c4\u03bf \u03ba\u03ac\u03c4\u03c9 \u03bc\u03ad\u03c1\u03bf\u03c2. \u03a4\u03bf CarPlay \u03b5\u03c0\u03b1\u03bd\u03b1\u03c3\u03c5\u03bd\u03b4\u03ad\u03b5\u03c4\u03b1\u03b9 \u03bc\u03b5\u03c4\u03ac.", "\u039a\u03b1\u03bd\u03bf\u03bd\u03b9\u03ba\u03cc", "\u0391\u03bd\u03ac\u03c0\u03bf\u03b4\u03b1", "\u0391\u03bd\u03b5\u03bd\u03b5\u03c1\u03b3\u03cc",
            "\u0395\u03bd\u03b1\u03bb\u03bb\u03ac\u03be", "\u039c\u03af\u03b1 \u03b3\u03c1\u03b1\u03bc\u03bc\u03ae", "\u03a4\u03af\u03c4\u03bb\u03bf\u03c2 \u03ba\u03b1\u03b9 \u03ba\u03b1\u03bb\u03bb\u03b9\u03c4\u03ad\u03c7\u03bd\u03b7\u03c2 \u03c3\u03c4\u03bf\u03bd \u03c0\u03af\u03bd\u03b1\u03ba\u03b1", "\u0391\u03bd\u03c4\u03af \u03b3\u03b9\u03b1 \u03c4\u03bf \u03ba\u03b5\u03af\u03bc\u03b5\u03bd\u03bf Apple CarPlay.",
            "\u0395\u03be\u03ce\u03c6\u03c5\u03bb\u03bb\u03bf \u03c3\u03c4\u03bf\u03bd \u03c0\u03af\u03bd\u03b1\u03ba\u03b1", "\u0394\u03b7\u03bb\u03ce\u03bd\u03b5\u03b9 \u03c4\u03b7\u03bd \u03c0\u03b7\u03b3\u03ae \u03c3\u03c4\u03bf\u03bd \u03c0\u03af\u03bd\u03b1\u03ba\u03b1 \u03c9\u03c2 USB. \u03a7\u03c1\u03b5\u03b9\u03ac\u03b6\u03b5\u03c4\u03b1\u03b9 \u03c4\u03af\u03c4\u03bb\u03bf \u03ba\u03b1\u03b9 \u03ba\u03b1\u03bb\u03bb\u03b9\u03c4\u03ad\u03c7\u03bd\u03b7.", "\u0393\u03bb\u03ce\u03c3\u03c3\u03b1 / Language", "\u0391\u03c5\u03c4\u03cc\u03bc\u03b1\u03c4\u03b1: \u03b7 \u03b3\u03bb\u03ce\u03c3\u03c3\u03b1 \u03c4\u03bf\u03c5 \u03c1\u03b1\u03b4\u03b9\u03bf\u03c6\u03ce\u03bd\u03bf\u03c5.",
            "\u0395\u03c0\u03b1\u03bd\u03b1\u03c6\u03bf\u03c1\u03ac \u03c1\u03c5\u03b8\u03bc\u03af\u03c3\u03b5\u03c9\u03bd", "\u0395\u03c0\u03b1\u03bd\u03b1\u03c6\u03ad\u03c1\u03b5\u03b9 \u03cc\u03bb\u03b5\u03c2 \u03c4\u03b9\u03c2 \u03b3\u03c1\u03b1\u03bc\u03bc\u03ad\u03c2 \u03c3\u03c4\u03b9\u03c2 \u03c4\u03b9\u03bc\u03ad\u03c2 \u03c4\u03bf\u03c5 \u03c0\u03b1\u03ba\u03ad\u03c4\u03bf\u03c5. \u039c\u03b5\u03c4\u03ac \u03c0\u03b1\u03c4\u03ae\u03c3\u03c4\u03b5 \u0391\u03c0\u03bf\u03b8\u03ae\u03ba\u03b5\u03c5\u03c3\u03b7.", "\u0391\u03c5\u03c4\u03cc\u03bc\u03b1\u03c4\u03b1", "\u0395\u03c0\u03ac\u03bd\u03c9",
            "\u0391\u03c1\u03b9\u03c3\u03c4\u03b5\u03c1\u03ac", "\u0394\u03b5\u03be\u03b9\u03ac", "\u039a\u03ad\u03bd\u03c4\u03c1\u03bf", "\u0398\u03ad\u03c3\u03b7 \u03c4\u03c9\u03bd \u03b5\u03bd\u03b4\u03b5\u03af\u03be\u03b5\u03c9\u03bd",
            "\u03a0\u03bf\u03cd \u03c4\u03bf\u03c0\u03bf\u03b8\u03b5\u03c4\u03b5\u03af \u03c4\u03bf iPhone \u03c4\u03b7\u03bd \u03ba\u03ac\u03c1\u03c4\u03b1 \u03c3\u03c4\u03c1\u03bf\u03c6\u03ae\u03c2, \u03c4\u03b7\u03bd \u03ce\u03c1\u03b1 \u03ac\u03c6\u03b9\u03be\u03b7\u03c2 \u03ba\u03b1\u03b9 \u03c4\u03b7\u03bd \u03c0\u03b9\u03bd\u03b1\u03ba\u03af\u03b4\u03b1. \u039c\u03b5\u03c4\u03ac \u03c4\u03bf CarPlay \u03c3\u03c5\u03bd\u03b4\u03ad\u03b5\u03c4\u03b1\u03b9 \u03be\u03b1\u03bd\u03ac.", "\u03a1\u03b1\u03b4\u03b9\u03cc\u03c6\u03c9\u03bd\u03bf \u03ba\u03b1\u03b9 \u03c0\u03b1\u03ba\u03ad\u03c4\u03bf", "\u0388\u03ba\u03b4\u03bf\u03c3\u03b7 HMI", "Skin",
            "\u0394\u03b9\u03b1\u03ba\u03cc\u03c0\u03c4\u03b7\u03c2 \u03c0\u03c1\u03bf\u03c3\u03c4\u03b1\u03c3\u03af\u03b1\u03c2", "\u0395\u03bd\u03b5\u03c1\u03b3\u03bf\u03c0\u03bf\u03b9\u03ae\u03b8\u03b7\u03ba\u03b5 - \u03cc\u03bb\u03b1 \u03c3\u03b5 \u03b7\u03c1\u03b5\u03bc\u03af\u03b1", "\u0394\u03b5\u03bd \u03b5\u03bd\u03b5\u03c1\u03b3\u03bf\u03c0\u03bf\u03b9\u03ae\u03b8\u03b7\u03ba\u03b5", "\u0394\u03b5\u03b4\u03bf\u03bc\u03ad\u03bd\u03b1 \u03b2\u03b5\u03bb\u03ce\u03bd \u03bc\u03b5\u03c4\u03b1\u03b4\u03cc\u03b8\u03b7\u03ba\u03b1\u03bd",
            "\u039a\u03bf\u03bc\u03bc\u03ac\u03c4\u03b9 \u03b1\u03c0\u03cc \u03c4\u03bf iPhone", "\u0395\u03be\u03ce\u03c6\u03c5\u03bb\u03bb\u03bf", "\u03a0\u03c1\u03bf\u03c3\u03c6\u03ad\u03c1\u03b8\u03b7\u03ba\u03b5 \u03c3\u03c4\u03bf\u03bd \u03c0\u03af\u03bd\u03b1\u03ba\u03b1", "\u03a5\u03c0\u03ac\u03c1\u03c7\u03b5\u03b9 \u03b1\u03c1\u03c7\u03b5\u03af\u03bf \u03b5\u03b9\u03ba\u03cc\u03bd\u03b1\u03c2, \u03b4\u03b5\u03bd \u03c0\u03c1\u03bf\u03c3\u03c6\u03ad\u03c1\u03b8\u03b7\u03ba\u03b5",
            "\u03a7\u03c9\u03c1\u03af\u03c2 \u03b1\u03c1\u03c7\u03b5\u03af\u03bf \u03b5\u03b9\u03ba\u03cc\u03bd\u03b1\u03c2", "\u03a3\u03c6\u03ac\u03bb\u03bc\u03b1\u03c4\u03b1 \u03bc\u03b5\u03bd\u03bf\u03cd", "\u0391\u03bd\u03b1\u03bd\u03ad\u03c9\u03c3\u03b7", "\u0391\u03c0\u03bf\u03b8\u03ae\u03ba\u03b5\u03c5\u03c3\u03b7 \u03b1\u03c1\u03c7\u03b5\u03af\u03c9\u03bd \u03ba\u03b1\u03c4\u03b1\u03b3\u03c1\u03b1\u03c6\u03ae\u03c2 \u03c3\u03c4\u03b7\u03bd \u03ba\u03ac\u03c1\u03c4\u03b1",
            "\u0391\u03c0\u03bf\u03b8\u03ae\u03ba\u03b5\u03c5\u03c3\u03b7 \u03b1\u03c1\u03c7\u03b5\u03af\u03c9\u03bd \u03ba\u03b1\u03c4\u03b1\u03b3\u03c1\u03b1\u03c6\u03ae\u03c2, \u03b1\u03c6\u03ae\u03c3\u03c4\u03b5 \u03c4\u03b7\u03bd \u03ba\u03ac\u03c1\u03c4\u03b1 \u03bc\u03ad\u03c3\u03b1.", "\u0391\u03c0\u03bf\u03b8\u03b7\u03ba\u03b5\u03cd\u03c4\u03b7\u03ba\u03b5 \u03c3\u03c4\u03b7\u03bd \u03ba\u03ac\u03c1\u03c4\u03b1: logs-from-menu /", "\u0394\u03b5\u03bd \u03b2\u03c1\u03ad\u03b8\u03b7\u03ba\u03b5 \u03ba\u03ac\u03c1\u03c4\u03b1. \u03a4\u03bf\u03c0\u03bf\u03b8\u03b5\u03c4\u03ae\u03c3\u03c4\u03b5 \u03c4\u03b7\u03bd \u03ba\u03ac\u03c1\u03c4\u03b1 \u03ba\u03b1\u03b9 \u03c0\u03b1\u03c4\u03ae\u03c3\u03c4\u03b5 \u03be\u03b1\u03bd\u03ac.", "\u0394\u03b5\u03bd \u03b5\u03af\u03bd\u03b1\u03b9 \u03b4\u03c5\u03bd\u03b1\u03c4\u03ae \u03b7 \u03b5\u03b3\u03b3\u03c1\u03b1\u03c6\u03ae \u03c3\u03c4\u03b7\u03bd \u03ba\u03ac\u03c1\u03c4\u03b1. \u0391\u03c6\u03ae\u03c3\u03c4\u03b5 \u03c4\u03b7 \u03bc\u03ad\u03c3\u03b1 \u03ba\u03b1\u03b9 \u03b5\u03c0\u03b1\u03bd\u03b5\u03ba\u03ba\u03b9\u03bd\u03ae\u03c3\u03c4\u03b5 \u03c4\u03bf \u03c1\u03b1\u03b4\u03b9\u03cc\u03c6\u03c9\u03bd\u03bf.",
            "\u0386\u03bb\u03bb\u03b1\u03be\u03b5 \u00b7 \u03b1\u03c0\u03bf\u03b8\u03b7\u03ba\u03b5\u03cd\u03c3\u03c4\u03b5", "\u0399\u03c3\u03c7\u03cd\u03b5\u03b9 \u03bc\u03cc\u03bd\u03bf \u03bc\u03ad\u03c7\u03c1\u03b9 \u03bd\u03b1 \u03c3\u03b2\u03ae\u03c3\u03b5\u03b9 \u03c4\u03bf \u03c1\u03b1\u03b4\u03b9\u03cc\u03c6\u03c9\u03bd\u03bf", "\u03a0\u03af\u03bd\u03b1\u03ba\u03b1\u03c2", "\u039f\u03b9 \u03c1\u03c5\u03b8\u03bc\u03af\u03c3\u03b5\u03b9\u03c2 \u03b4\u03b5\u03bd \u03b5\u03c6\u03b1\u03c1\u03bc\u03cc\u03c3\u03c4\u03b7\u03ba\u03b1\u03bd",
            "\u03a0\u03af\u03c3\u03c9", "\u0391\u03c0\u03cc\u03c1\u03c1\u03b9\u03c8\u03b7", "\u0391\u03c0\u03cc\u03c1\u03c1\u03b9\u03c8\u03b7 \u03ba\u03b1\u03b9 \u03ad\u03be\u03bf\u03b4\u03bf\u03c2", "\u03a3\u03c5\u03bd\u03ad\u03c7\u03b5\u03b9\u03b1 \u03b5\u03c0\u03b5\u03be\u03b5\u03c1\u03b3\u03b1\u03c3\u03af\u03b1\u03c2",
            "\u0397 \u03b1\u03c0\u03bf\u03b8\u03ae\u03ba\u03b5\u03c5\u03c3\u03b7 \u03c3\u03c5\u03bd\u03b4\u03ad\u03b5\u03b9 \u03be\u03b1\u03bd\u03ac \u03c4\u03bf CarPlay \u03b3\u03b9\u03b1 \u03bb\u03af\u03b3\u03bf \u03b1\u03bd \u03c4\u03bf \u03b1\u03c0\u03b1\u03b9\u03c4\u03b5\u03af \u03bc\u03b9\u03b1 \u03c1\u03cd\u03b8\u03bc\u03b9\u03c3\u03b7.", "\u0392\u03bf\u03ae\u03b8\u03b5\u03b9\u03b1", "\u03a0\u03bb\u03b7\u03c1\u03bf\u03c6\u03bf\u03c1\u03af\u03b5\u03c2", "\u0392\u03bf\u03ae\u03b8\u03b5\u03b9\u03b1",
            "\u03a7\u03c9\u03c1\u03af\u03c2 \u03b4\u03b5\u03b4\u03bf\u03bc\u03ad\u03bd\u03b1", "\u0394\u03b5\u03bd \u03c5\u03c0\u03ac\u03c1\u03c7\u03b5\u03b9 \u03b2\u03bf\u03ae\u03b8\u03b5\u03b9\u03b1 \u03c3\u03b5 \u03b1\u03c5\u03c4\u03ae \u03c4\u03b7 \u03c3\u03b5\u03bb\u03af\u03b4\u03b1", "\u0391\u03bd\u03b5\u03bd\u03b5\u03c1\u03b3\u03cc", "\u0395\u03bd\u03b5\u03c1\u03b3\u03cc",
            "\u0391\u03c0\u03bf\u03b8\u03ae\u03ba\u03b5\u03c5\u03c3\u03b7", "\u03a4\u03c1\u03ad\u03c7\u03bf\u03c5\u03c3\u03b1 \u03b5\u03c0\u03b9\u03bb\u03bf\u03b3\u03ae", "\u03a1\u03c5\u03b8\u03bc\u03af\u03c3\u03b5\u03b9\u03c2", "\u039c\u03b7 \u03b1\u03c0\u03bf\u03b8\u03b7\u03ba\u03b5\u03c5\u03bc\u03ad\u03bd\u03b5\u03c2 \u03b1\u03bb\u03bb\u03b1\u03b3\u03ad\u03c2"
        };
    }

    private static String[] es() {
        return new String[] {
            "M\u00fasica", "Mapa en el cuadro", "Vista, hora de llegada, posici\u00f3n de las indicaciones, encuadre del mapa", "Flechas y textos",
            "Flechas de la radio junto al mapa y su texto", "T\u00edtulo, car\u00e1tula, CarPlay en la pantalla MEDIA", "Teclas del volante", "Cambiar la vista del mapa, zoom",
            "Imagen y velocidad", "V\u00eda de la imagen, im\u00e1genes por segundo", "Informaci\u00f3n", "Estado y versi\u00f3n, nada que ajustar",
            "Apagado: sin mapa, las flechas y los textos se mantienen. La radio vuelve a conectar CarPlay despu\u00e9s.", "Vista del mapa", "Tambi\u00e9n con la tecla OK del volante.", "Con indicaciones",
            "Solo mapa", "Colores del mapa", "Autom\u00e1tico: como el coche (modo d\u00eda/noche, tambi\u00e9n en t\u00fanel), como el mapa de f\u00e1brica.", "Siempre claro",
            "Siempre oscuro", "Coche directo (DSI)", "Prueba de colores", "Hora de llegada",
            "Solo en la vista con indicaciones.", "Se\u00f1al de l\u00edmite de velocidad", "La dibuja el tel\u00e9fono si su app de mapas lo permite. Para coches sin lectura de se\u00f1ales.", "Posici\u00f3n de las indicaciones",
            "Solo en la vista con indicaciones. Waze las muestra siempre arriba.", "La radio vuelve a conectar CarPlay tras guardar.", "Flechas de la radio", "Flecha de giro y distancia, tambi\u00e9n sin el mapa en el cuadro.",
            "Texto de la flecha", "Lo que dice la l\u00ednea junto a la flecha.", "Indicaci\u00f3n", "Calle siguiente",
            "Calle actual", "Textos largos", "Por turnos: el texto por partes, 3 segundos cada una.", "CarPlay en la pantalla MEDIA",
            "MEDIA y USB sin memoria muestran la pista del iPhone y la controlan.", "Cambiar la vista con OK", "Cambia entre el mapa con indicaciones y solo el mapa.", "Mantener",
            "Pulsar dos veces", "Zoom del mapa en el volante", "El zoom del volante ampl\u00eda el mapa del iPhone. Funciona con Apple Maps y Google Maps, no con Waze.", "Imagen directa, sin conversi\u00f3n",
            "M\u00ednima carga para la radio. Vuelve sola si la imagen se corta demasiado.", "Im\u00e1genes por segundo", "Menos im\u00e1genes alivian la radio. Despu\u00e9s vuelve a conectar CarPlay.", "Pantalla de la radio: escala (%, iOS 26+)",
            "Solo desde iOS 26: cabe m\u00e1s en la pantalla de la radio. Despu\u00e9s CarPlay se vuelve a conectar.", "Ofrecer CarPlay al cuadro", "Encuadre del mapa", "Normal",
            "Veh\u00edculo centrado", "M\u00e1s mapa", "Centrado, m\u00e1s", "M\u00e1s mapa +",
            "Centrado, m\u00e1s +", "Borde superior del mapa", "El iPhone coloca la se\u00f1al y los datos debajo de esta l\u00ednea. CarPlay se vuelve a conectar despu\u00e9s.", "Borde inferior del mapa",
            "El iPhone deja libres tantas l\u00edneas en la parte inferior. CarPlay se vuelve a conectar despu\u00e9s.", "Normal", "Invertido", "Apagado",
            "Por turnos", "Una l\u00ednea", "T\u00edtulo y artista en el cuadro", "En lugar del texto Apple CarPlay.",
            "Car\u00e1tula en el cuadro", "Anuncia la fuente al cuadro como USB. Necesita t\u00edtulo y artista.", "Idioma / Language", "Autom\u00e1tico: el idioma de la radio.",
            "Restablecer ajustes", "Devuelve todas las l\u00edneas a los valores del paquete. Despu\u00e9s pulse Guardar.", "Autom\u00e1tico", "Arriba",
            "Izquierda", "Derecha", "Centro", "Posici\u00f3n de las indicaciones",
            "D\u00f3nde coloca el iPhone la tarjeta de giro, la hora de llegada y la se\u00f1al. Despu\u00e9s CarPlay se vuelve a conectar.", "Radio y paquete", "Versi\u00f3n HMI", "Skin",
            "Interruptor de protecci\u00f3n", "Disparado - todo en reposo", "No disparado", "Datos de flecha transmitidos",
            "Pista del iPhone", "Car\u00e1tula", "Ofrecida al cuadro", "Archivo de imagen presente, no ofrecido",
            "Sin archivo de imagen", "Fallos del men\u00fa", "Actualizar", "Guardar registros en la tarjeta",
            "Guardando los registros, deje la tarjeta puesta.", "Guardado en la tarjeta: logs-from-menu /", "No se encontr\u00f3 tarjeta. Ins\u00e9rtela y pulse de nuevo.", "No se puede escribir en la tarjeta. D\u00e9jela puesta y reinicie la radio.",
            "Modificado \u00b7 guarde, por favor", "Solo vale hasta que se apague la radio", "Cuadro", "Los ajustes no se aplicaron",
            "Atr\u00e1s", "Descartar", "Descartar y salir", "Seguir editando",
            "Guardar vuelve a conectar CarPlay un momento si un ajuste lo requiere.", "Ayuda", "Informaci\u00f3n", "Ayuda",
            "Sin datos", "No hay ayuda en esta p\u00e1gina", "Apagado", "Encendido",
            "Guardar", "Selecci\u00f3n actual", "Ajustes", "Cambios sin guardar"
        };
    }

    private static String[] et() {
        return new String[] {
            "Muusika", "Kaart n\u00e4idikuplokis", "Vaade, saabumisaeg, juhiste asukoht, kaardi v\u00e4ljal\u00f5ige", "Nooled ja tekstid",
            "Raadio nooled kaardi k\u00f5rval ja nende tekst", "Lugu, kaanepilt, CarPlay MEDIA-ekraanil", "Roolinupud", "Kaardivaate vahetus, suum",
            "Pilt ja kiirus", "Pildi tee, pilte sekundis", "Teave", "Olek ja versioon, midagi pole seadistada",
            "V\u00e4ljas: kaarti pole, nooled ja tekstid j\u00e4\u00e4vad. Raadio \u00fchendab CarPlay seej\u00e4rel uuesti.", "Kaardivaade", "Ka rooli OK-nupuga.", "Juhistega",
            "Ainult kaart", "Kaardi v\u00e4rvid", "Automaatne: nagu auto (p\u00e4eva-/\u00f6\u00f6re\u017eiim, ka tunnelis), nagu tehasekaart.", "Alati hele",
            "Alati tume", "Auto otse (DSI)", "V\u00e4rvitest", "Saabumisaeg",
            "Ainult juhistega vaates.", "Kiiruspiirangu m\u00e4rk", "Telefon joonistab selle, kui kaardirakendus seda oskab. M\u00e4rgituvastuseta autodele.", "Juhiste asukoht",
            "Ainult juhistega vaates. Waze n\u00e4itab neid alati \u00fcleval.", "Raadio \u00fchendab CarPlay p\u00e4rast salvestamist uuesti.", "Raadio nooled", "P\u00f6\u00f6rdenool ja kaugus, ka ilma kaardita n\u00e4idikuplokis.",
            "Noole tekst", "Mida \u00fctleb rida noole k\u00f5rval.", "Juhis", "J\u00e4rgmine t\u00e4nav",
            "Praegune t\u00e4nav", "Pikad tekstid", "Kordam\u00f6\u00f6da: tekst osadena, iga\u00fcks 3 sekundit.", "CarPlay MEDIA-ekraanil",
            "MEDIA ja USB ilma pulgata n\u00e4itavad iPhone'i lugu ja juhivad seda.", "Vaate vahetus OK-nupuga", "Vahetab juhistega kaardi ja ainult kaardi vahel.", "Hoia all",
            "Vajuta kaks korda", "Kaardi suum roolilt", "Rooli suum suumib iPhone'i kaarti. T\u00f6\u00f6tab Apple Mapsi ja Google Mapsiga, mitte Waze\u2019iga.", "Pilt otse, teisendamata",
            "V\u00e4ikseim koormus raadiole. L\u00e4heb ise tagasi, kui pilt liiga tihti katkeb.", "Pilte sekundis", "V\u00e4hem pilte kergendab raadiot. Seej\u00e4rel \u00fchendab see CarPlay uuesti.", "Raadio ekraan: skaala (%, iOS 26+)",
            "Ainult alates iOS 26: raadio ekraanile mahub rohkem. Seej\u00e4rel \u00fchendub CarPlay uuesti.", "Paku CarPlay n\u00e4idikuplokile", "Kaardi v\u00e4ljal\u00f5ige", "Tavaline",
            "Auto keskel", "Rohkem kaarti", "Keskel, rohkem", "Rohkem kaarti +",
            "Keskel, rohkem +", "Kaardi \u00fclemine serv", "iPhone paigutab m\u00e4rgi ja n\u00e4idud sellest reast allapoole. Seej\u00e4rel \u00fchendub CarPlay uuesti.", "Kaardi alumine serv",
            "iPhone j\u00e4tab alla nii palju ridu vabaks. Seej\u00e4rel \u00fchendub CarPlay uuesti.", "Tavaline", "Vastupidi", "V\u00e4ljas",
            "Kordam\u00f6\u00f6da", "\u00dcks rida", "Pealkiri ja esitaja n\u00e4idikuplokis", "Teksti Apple CarPlay asemel.",
            "Kaanepilt n\u00e4idikuplokis", "Teatab n\u00e4idikuplokile allikaks USB. Vajab pealkirja ja esitajat.", "Keel / Language", "Automaatne: raadio keel.",
            "L\u00e4htesta seaded", "Taastab k\u00f5ik read paketi v\u00e4\u00e4rtustele. Seej\u00e4rel vajutage Salvesta.", "Automaatne", "\u00dcleval",
            "Vasakul", "Paremal", "Keskel", "N\u00e4itude asukoht",
            "Kuhu iPhone paneb p\u00f6\u00f6rdekaardi, saabumisaja ja m\u00e4rgi. Seej\u00e4rel \u00fchendub CarPlay uuesti.", "Raadio ja pakett", "HMI versioon", "Skin",
            "Kaitsel\u00fcliti", "Rakendunud - k\u00f5ik puhkab", "Pole rakendunud", "Nooleandmed edastatud",
            "Lugu iPhone'ist", "Kaanepilt", "Pakutud n\u00e4idikuplokile", "Pildifail on olemas, pole pakutud",
            "Pildifaili pole", "Men\u00fc\u00fc vead", "V\u00e4rskenda", "Salvesta logid kaardile",
            "Logide salvestamine, j\u00e4tke kaart sisse.", "Salvestatud kaardile: logs-from-menu /", "Kaarti ei leitud. Sisestage kaart ja vajutage uuesti.", "Kaardile ei saa kirjutada. J\u00e4tke see sisse ja taask\u00e4ivitage raadio.",
            "Muudetud \u00b7 palun salvestage", "Kehtib ainult raadio v\u00e4ljal\u00fclitamiseni", "N\u00e4idikuplokk", "Seadeid ei rakendatud",
            "Tagasi", "Loobu", "Loobu ja v\u00e4lju", "J\u00e4tka muutmist",
            "Salvestamine \u00fchendab CarPlay hetkeks uuesti, kui seade seda n\u00f5uab.", "Abi", "Teave", "Abi",
            "Andmed puuduvad", "Sellel lehel abi pole", "V\u00e4ljas", "Sees",
            "Salvesta", "Praegune valik", "Seaded", "Salvestamata muudatused"
        };
    }

    private static String[] fi() {
        return new String[] {
            "Musiikki", "Kartta mittaristossa", "N\u00e4kym\u00e4, saapumisaika, ohjeiden paikka, kartan rajaus", "Nuolet ja tekstit",
            "Radion nuolet kartan vieress\u00e4 ja niiden teksti", "Kappale, kansikuva, CarPlay MEDIA-n\u00e4yt\u00f6ss\u00e4", "Ohjauspy\u00f6r\u00e4n painikkeet", "Vaihda karttan\u00e4kym\u00e4\u00e4, zoomaus",
            "Kuva ja nopeus", "Kuvan reitti, kuvia sekunnissa", "Tiedot", "Tila ja versio, ei asetettavaa",
            "Pois: ei karttaa, nuolet ja tekstit j\u00e4\u00e4v\u00e4t. Radio yhdist\u00e4\u00e4 CarPlayn sen j\u00e4lkeen uudelleen.", "Karttan\u00e4kym\u00e4", "My\u00f6s ohjauspy\u00f6r\u00e4n OK-painikkeella.", "Ohjeiden kanssa",
            "Vain kartta", "Kartan v\u00e4rit", "Automaattinen: kuten auto (p\u00e4iv\u00e4/y\u00f6-tila, my\u00f6s tunnelissa), kuten tehdaskartta.", "Aina vaalea",
            "Aina tumma", "Auto suoraan (DSI)", "V\u00e4ritesti", "Saapumisaika",
            "Vain n\u00e4kym\u00e4ss\u00e4, jossa on ohjeet.", "Nopeusrajoitusmerkki", "Puhelin piirt\u00e4\u00e4 sen, jos karttasovellus osaa. Autoille, joissa ei ole merkkien tunnistusta.", "Ohjeiden paikka",
            "Vain n\u00e4kym\u00e4ss\u00e4, jossa on ohjeet. Waze n\u00e4ytt\u00e4\u00e4 ne aina ylh\u00e4\u00e4ll\u00e4.", "Radio yhdist\u00e4\u00e4 CarPlayn uudelleen tallennuksen j\u00e4lkeen.", "Radion nuolet", "K\u00e4\u00e4ntymisnuoli ja et\u00e4isyys, my\u00f6s ilman karttaa mittaristossa.",
            "Nuolen teksti", "Mit\u00e4 nuolen vieress\u00e4 oleva rivi kertoo.", "Ohje", "Seuraava katu",
            "Nykyinen katu", "Pitk\u00e4t tekstit", "Vuorotellen: teksti osissa, kukin 3 sekuntia.", "CarPlay MEDIA-n\u00e4yt\u00f6ss\u00e4",
            "MEDIA ja USB ilman tikkua n\u00e4ytt\u00e4v\u00e4t iPhonen kappaleen ja ohjaavat sit\u00e4.", "Vaihda n\u00e4kym\u00e4\u00e4 OK-painikkeella", "Vaihtaa ohjeellisen kartan ja pelk\u00e4n kartan v\u00e4lill\u00e4.", "Pid\u00e4 painettuna",
            "Paina kahdesti", "Kartan zoomaus ratista", "Ratin zoomaus zoomaa iPhonen karttaa. Toimii Apple Mapsissa ja Google Mapsissa, ei Wazessa.", "Kuva suoraan, ilman muunnosta",
            "Pienin kuorma radiolle. Palaa itsest\u00e4\u00e4n, jos kuva katkeaa liian usein.", "Kuvia sekunnissa", "V\u00e4hemm\u00e4n kuvia kevent\u00e4\u00e4 radiota. Se yhdist\u00e4\u00e4 CarPlayn sen j\u00e4lkeen uudelleen.", "Radion n\u00e4ytt\u00f6: skaalaus (%, iOS 26+)",
            "Vain iOS 26:sta alkaen: radion n\u00e4yt\u00f6lle mahtuu enemm\u00e4n. Sen j\u00e4lkeen CarPlay yhdist\u00e4\u00e4 uudelleen.", "Tarjoa CarPlay mittaristolle", "Kartan rajaus", "Normaali",
            "Auto keskell\u00e4", "Enemm\u00e4n karttaa", "Keskell\u00e4, enemm\u00e4n", "Enemm\u00e4n karttaa +",
            "Keskell\u00e4, enemm\u00e4n +", "Kartan yl\u00e4reuna", "iPhone sijoittaa merkin ja tiedot t\u00e4m\u00e4n rivin alapuolelle. CarPlay yhdistet\u00e4\u00e4n sen j\u00e4lkeen uudelleen.", "Kartan alareuna",
            "iPhone j\u00e4tt\u00e4\u00e4 alareunaan n\u00e4in monta rivi\u00e4 vapaaksi. CarPlay yhdistet\u00e4\u00e4n sen j\u00e4lkeen uudelleen.", "Normaali", "K\u00e4\u00e4nteinen", "Pois",
            "Vuorotellen", "Yksi rivi", "Kappale ja esitt\u00e4j\u00e4 mittaristossa", "Tekstin Apple CarPlay tilalla.",
            "Kansikuva mittaristossa", "Ilmoittaa l\u00e4hteen mittaristolle USB:n\u00e4. Vaatii kappaleen ja esitt\u00e4j\u00e4n.", "Kieli / Language", "Automaattinen: radion kieli.",
            "Palauta asetukset", "Palauttaa kaikki rivit paketin arvoihin. Paina sitten Tallenna.", "Automaattinen", "Ylh\u00e4\u00e4ll\u00e4",
            "Vasemmalla", "Oikealla", "Keskell\u00e4", "N\u00e4ytt\u00f6jen sijainti",
            "Mihin iPhone sijoittaa k\u00e4\u00e4nn\u00f6skortin, saapumisajan ja merkin. Sen j\u00e4lkeen CarPlay yhdist\u00e4\u00e4 uudelleen.", "Radio ja paketti", "HMI-versio", "Skin",
            "Suojakytkin", "Lauennut - kaikki lep\u00e4\u00e4", "Ei lauennut", "Nuolitiedot v\u00e4litetty",
            "Kappale iPhonesta", "Kansikuva", "Tarjottu mittaristolle", "Kuvatiedosto on, ei tarjottu",
            "Ei kuvatiedostoa", "Valikon virheet", "P\u00e4ivit\u00e4", "Tallenna lokit kortille",
            "Lokeja tallennetaan, j\u00e4t\u00e4 kortti paikalleen.", "Tallennettu kortille: logs-from-menu /", "Korttia ei l\u00f6ytynyt. Aseta kortti ja paina uudelleen.", "Kortille ei voi kirjoittaa. J\u00e4t\u00e4 se paikalleen ja k\u00e4ynnist\u00e4 radio uudelleen.",
            "Muutettu \u00b7 tallenna", "Toimii vain, kunnes radio sammutetaan", "Mittaristo", "Asetuksia ei otettu k\u00e4ytt\u00f6\u00f6n",
            "Takaisin", "Hylk\u00e4\u00e4", "Hylk\u00e4\u00e4 ja poistu", "Jatka muokkausta",
            "Tallennus yhdist\u00e4\u00e4 CarPlayn hetkeksi uudelleen, jos asetus sit\u00e4 vaatii.", "Ohje", "Tiedot", "Ohje",
            "Ei tietoja", "T\u00e4ll\u00e4 sivulla ei ole ohjetta", "Pois", "P\u00e4\u00e4ll\u00e4",
            "Tallenna", "Nykyinen valinta", "Asetukset", "Tallentamattomia muutoksia"
        };
    }

    private static String[] fr() {
        return new String[] {
            "Musique", "Carte dans le combin\u00e9", "Vue, heure d'arriv\u00e9e, position des instructions, cadrage de la carte", "Fl\u00e8ches et textes",
            "Fl\u00e8ches de l'autoradio \u00e0 c\u00f4t\u00e9 de la carte et leur texte", "Titre, pochette, CarPlay sur l'\u00e9cran MEDIA", "Touches du volant", "Changer la vue de la carte, zoom",
            "Image et vitesse", "Mode vid\u00e9o, images par seconde", "Informations", "\u00c9tat et version, rien \u00e0 r\u00e9gler",
            "D\u00e9sactiv\u00e9 : pas de carte, fl\u00e8ches et textes conserv\u00e9s. Reconnexion CarPlay ensuite.", "Vue de la carte", "Aussi avec la touche OK du volant.", "Avec instructions",
            "Carte seule", "Couleurs de la carte", "Automatique : selon l'\u00e9clairage du v\u00e9hicule (jour/nuit, tunnels), comme d'origine.", "Toujours clair",
            "Toujours sombre", "Voiture en direct (DSI)", "Test des couleurs", "Heure d'arriv\u00e9e",
            "Seulement dans la vue avec instructions.", "Panneau de limitation de vitesse", "Affich\u00e9 par l'iPhone si l'appli GPS le g\u00e8re (utile sans lecture des panneaux).", "Position des instructions",
            "Seulement dans la vue avec instructions. Waze les affiche toujours en haut.", "L'autoradio reconnecte CarPlay apr\u00e8s l'enregistrement.", "Fl\u00e8ches de l'autoradio", "Fl\u00e8che de virage et distance, aussi sans la carte dans le combin\u00e9.",
            "Texte pr\u00e8s de la fl\u00e8che", "Ce qu'indique la ligne \u00e0 c\u00f4t\u00e9 de la fl\u00e8che.", "Instruction", "Rue suivante",
            "Rue actuelle", "Textes longs", "En alternance : le texte par parties, 3 secondes chacune.", "CarPlay sur l'\u00e9cran MEDIA",
            "MEDIA et USB (sans cl\u00e9) affichent et pilotent le morceau de l'iPhone.", "Changer la vue avec OK", "Alterne entre la carte avec instructions et la carte seule.", "Maintenir",
            "Appuyer deux fois", "Zoom de la carte au volant", "Le zoom au volant zoome la carte de l'iPhone. Fonctionne avec Apple Plans et Google Maps, pas avec Waze.", "Flux vid\u00e9o direct (sans conversion)",
            "Charge minimale pour l'autoradio. Revient tout seul si l'image se coupe trop souvent.", "Images par seconde", "Moins d'images soulagent l'autoradio. Il reconnecte ensuite CarPlay.", "\u00c9cran de l'autoradio : \u00e9chelle (%, iOS 26+)",
            "Seulement \u00e0 partir d'iOS 26 : l'\u00e9cran de l'autoradio affiche plus de contenu. CarPlay se reconnecte ensuite.", "Afficher CarPlay sur le combin\u00e9", "Cadrage de la carte", "Normal",
            "V\u00e9hicule centr\u00e9", "Plus de carte", "Centr\u00e9, \u00e9largi", "Plus de carte +",
            "Centr\u00e9, \u00e9largi +", "Bord sup\u00e9rieur de la carte", "L'iPhone place le panneau et les indications sous cette ligne. CarPlay se reconnecte ensuite.", "Bord inf\u00e9rieur de la carte",
            "L'iPhone laisse autant de lignes libres en bas. CarPlay se reconnecte ensuite.", "Normal", "Invers\u00e9", "Arr\u00eat",
            "En alternance", "Une ligne", "Titre et artiste dans le combin\u00e9", "\u00c0 la place du texte Apple CarPlay.",
            "Pochette dans le combin\u00e9", "Simule une source USB sur le combin\u00e9. N\u00e9cessite titre et artiste.", "Langue / Language", "Automatique : la langue de l'autoradio.",
            "R\u00e9initialiser les r\u00e9glages", "Remet toutes les lignes aux valeurs du paquet. Appuyez ensuite sur Enregistrer.", "Automatique", "En haut",
            "\u00c0 gauche", "\u00c0 droite", "Au centre", "Position des indications",
            "O\u00f9 l'iPhone place la carte de direction, l'heure d'arriv\u00e9e et le panneau. CarPlay se reconnecte ensuite.", "Autoradio et paquet", "Version HMI", "Skin",
            "S\u00e9curit\u00e9 anti-plantage", "D\u00e9clench\u00e9e - module mis en veille", "Non d\u00e9clench\u00e9e", "Donn\u00e9es de guidage transmises",
            "Titre de l'iPhone", "Pochette", "Envoy\u00e9e au combin\u00e9", "Image pr\u00e9sente, non envoy\u00e9e",
            "Pas de fichier image", "Erreurs du menu", "Actualiser", "Exporter les journaux sur la carte SD",
            "Enregistrement des journaux, laissez la carte en place.", "Enregistr\u00e9 sur la carte : logs-from-menu /", "Aucune carte trouv\u00e9e. Ins\u00e9rez la carte et appuyez \u00e0 nouveau.", "Impossible d'\u00e9crire sur la carte. Laissez-la en place et red\u00e9marrez l'autoradio.",
            "Modifi\u00e9 \u00b7 veuillez enregistrer", "Valable uniquement jusqu'\u00e0 l'arr\u00eat de l'autoradio", "Combin\u00e9", "Les r\u00e9glages n'ont pas \u00e9t\u00e9 appliqu\u00e9s",
            "Retour", "Annuler", "Annuler et quitter", "Continuer \u00e0 modifier",
            "L'enregistrement reconnecte bri\u00e8vement CarPlay si n\u00e9cessaire.", "Aide", "Informations", "Aide",
            "Pas de donn\u00e9es", "Pas d'aide sur cette page", "Arr\u00eat", "Marche",
            "Enregistrer", "S\u00e9lection actuelle", "R\u00e9glages", "Modifications non enregistr\u00e9es"
        };
    }

    private static String[] hr() {
        return new String[] {
            "Glazba", "Karta u instrumentnoj plo\u010di", "Prikaz, vrijeme dolaska, mjesto uputa, isje\u010dak karte", "Strelice i tekstovi",
            "Strelice radija pokraj karte i njihov tekst", "Pjesma, omot, CarPlay na zaslonu MEDIA", "Tipke na upravlja\u010du", "Promjena prikaza karte, zum",
            "Slika i brzina", "Put slike, slika u sekundi", "Informacije", "Stanje i verzija, ni\u0161ta za podesiti",
            "Isklju\u010deno: nema karte, strelice i tekstovi ostaju. Radio zatim ponovno spaja CarPlay.", "Prikaz karte", "Tako\u0111er tipkom OK na upravlja\u010du.", "S uputama",
            "Samo karta", "Boje karte", "Automatski: kao vozilo (dnevni/no\u0107ni na\u010din, i u tunelu), kao tvorni\u010dka karta.", "Uvijek svijetlo",
            "Uvijek tamno", "Auto izravno (DSI)", "Test boja", "Vrijeme dolaska",
            "Samo u prikazu s uputama.", "Znak ograni\u010denja brzine", "Crta ga telefon ako njegova aplikacija karata to mo\u017ee. Za vozila bez prepoznavanja znakova.", "Mjesto uputa",
            "Samo u prikazu s uputama. Waze ih uvijek prikazuje gore.", "Radio ponovno spaja CarPlay nakon spremanja.", "Strelice radija", "Strelica skretanja i udaljenost, i bez karte u plo\u010di.",
            "Tekst uz strelicu", "\u0160to ka\u017ee redak pokraj strelice.", "Uputa", "Sljede\u0107a ulica",
            "Trenutna ulica", "Dugi tekstovi", "Naizmjence: tekst u dijelovima, svaki 3 sekunde.", "CarPlay na zaslonu MEDIA",
            "MEDIA i USB bez memorije prikazuju pjesmu s iPhonea i upravljaju njome.", "Promjena prikaza tipkom OK", "Mijenja izme\u0111u karte s uputama i same karte.", "Dr\u017eati",
            "Pritisnuti dvaput", "Zum karte s upravlja\u010da", "Zum s upravlja\u010da zumira kartu iPhonea. Radi s Apple Maps i Google Maps, ne s Wazeom.", "Slika izravno, bez pretvorbe",
            "Najmanje optere\u0107enje radija. Sam se vra\u0107a ako se slika pre\u010desto prekida.", "Slika u sekundi", "Manje slika rastere\u0107uje radio. Zatim ponovno spaja CarPlay.", "Zaslon radija: mjerilo (%, iOS 26+)",
            "Samo od iOS 26: na zaslon radija stane vi\u0161e. Nakon toga se CarPlay ponovno povezuje.", "Ponudi CarPlay instrumentnoj plo\u010di", "Isje\u010dak karte", "Normalno",
            "Vozilo u sredini", "Vi\u0161e karte", "U sredini, vi\u0161e", "Vi\u0161e karte +",
            "U sredini, vi\u0161e +", "Gornji rub karte", "iPhone postavlja znak i podatke ispod ovog retka. CarPlay se zatim ponovno povezuje.", "Donji rub karte",
            "iPhone ostavlja toliko redaka slobodnih na dnu. CarPlay se zatim ponovno povezuje.", "Normalno", "Obrnuto", "Isklju\u010deno",
            "Naizmjence", "Jedan redak", "Naslov i izvo\u0111a\u010d u plo\u010di", "Umjesto teksta Apple CarPlay.",
            "Omot u plo\u010di", "Javlja plo\u010di izvor kao USB. Treba naslov i izvo\u0111a\u010da.", "Jezik / Language", "Automatski: jezik radija.",
            "Vrati postavke", "Vra\u0107a sve retke na vrijednosti paketa. Zatim pritisnite Spremi.", "Automatski", "Gore",
            "Lijevo", "Desno", "Sredina", "Polo\u017eaj prikaza",
            "Gdje iPhone stavlja karticu skretanja, vrijeme dolaska i znak. Nakon toga se CarPlay ponovno povezuje.", "Radio i paket", "Verzija HMI", "Skin",
            "Za\u0161titna sklopka", "Aktivirana - sve miruje", "Nije aktivirana", "Podaci strelica proslije\u0111eni",
            "Pjesma s iPhonea", "Omot", "Ponu\u0111en plo\u010di", "Datoteka slike postoji, nije ponu\u0111ena",
            "Nema datoteke slike", "Pogre\u0161ke izbornika", "Osvje\u017ei", "Spremi zapise na karticu",
            "Spremanje zapisa, ostavite karticu unutra.", "Spremljeno na karticu: logs-from-menu /", "Kartica nije prona\u0111ena. Umetnite karticu i pritisnite ponovno.", "Na karticu se ne mo\u017ee pisati. Ostavite je unutra i ponovno pokrenite radio.",
            "Promijenjeno \u00b7 spremite", "Vrijedi samo dok se radio ne isklju\u010di", "Plo\u010da", "Postavke nisu primijenjene",
            "Natrag", "Odbaci", "Odbaci i iza\u0111i", "Nastavi ure\u0111ivati",
            "Spremanje nakratko ponovno spaja CarPlay ako postavka to tra\u017ei.", "Pomo\u0107", "Informacije", "Pomo\u0107",
            "Nema podataka", "Nema pomo\u0107i na ovoj stranici", "Isklju\u010deno", "Uklju\u010deno",
            "Spremi", "Trenutni odabir", "Postavke", "Nespremljene promjene"
        };
    }

    private static String[] hu() {
        return new String[] {
            "Zene", "T\u00e9rk\u00e9p a m\u0171szerfalon", "N\u00e9zet, \u00e9rkez\u00e9si id\u0151, az utas\u00edt\u00e1sok helye, t\u00e9rk\u00e9pkiv\u00e1g\u00e1s", "Nyilak \u00e9s sz\u00f6vegek",
            "A r\u00e1di\u00f3 nyilai a t\u00e9rk\u00e9p mellett \u00e9s a sz\u00f6veg\u00fck", "Sz\u00e1m, bor\u00edt\u00f3, CarPlay a MEDIA k\u00e9perny\u0151n", "Korm\u00e1nygombok", "T\u00e9rk\u00e9pn\u00e9zet v\u00e1lt\u00e1sa, nagy\u00edt\u00e1s",
            "K\u00e9p \u00e9s sebess\u00e9g", "A k\u00e9p \u00fatja, k\u00e9p m\u00e1sodpercenk\u00e9nt", "Inform\u00e1ci\u00f3", "\u00c1llapot \u00e9s verzi\u00f3, nincs mit be\u00e1ll\u00edtani",
            "Ki: nincs t\u00e9rk\u00e9p, a nyilak \u00e9s sz\u00f6vegek maradnak. A r\u00e1di\u00f3 ut\u00e1na \u00fajra csatlakoztatja a CarPlayt.", "T\u00e9rk\u00e9pn\u00e9zet", "A korm\u00e1ny OK gombj\u00e1val is.", "Utas\u00edt\u00e1sokkal",
            "Csak t\u00e9rk\u00e9p", "T\u00e9rk\u00e9p sz\u00ednei", "Automatikus: mint az aut\u00f3 (nappali/\u00e9jszakai m\u00f3d, alag\u00fatban is), mint a gy\u00e1ri t\u00e9rk\u00e9p.", "Mindig vil\u00e1gos",
            "Mindig s\u00f6t\u00e9t", "Aut\u00f3 k\u00f6zvetlen\u00fcl (DSI)", "Sz\u00ednteszt", "\u00c9rkez\u00e9si id\u0151",
            "Csak az utas\u00edt\u00e1sos n\u00e9zetben.", "Sebess\u00e9gkorl\u00e1toz\u00f3 t\u00e1bla", "A telefon rajzolja, ha a t\u00e9rk\u00e9palkalmaz\u00e1sa tudja. T\u00e1blafelismer\u00e9s n\u00e9lk\u00fcli aut\u00f3khoz.", "Az utas\u00edt\u00e1sok helye",
            "Csak az utas\u00edt\u00e1sos n\u00e9zetben. A Waze mindig fel\u00fcl mutatja \u0151ket.", "A r\u00e1di\u00f3 ment\u00e9s ut\u00e1n \u00fajra csatlakoztatja a CarPlayt.", "A r\u00e1di\u00f3 nyilai", "Kanyarod\u00e1si ny\u00edl \u00e9s t\u00e1vols\u00e1g, t\u00e9rk\u00e9p n\u00e9lk\u00fcl is a m\u0171szerfalon.",
            "A ny\u00edl sz\u00f6vege", "Amit a ny\u00edl melletti sor mutat.", "Utas\u00edt\u00e1s", "K\u00f6vetkez\u0151 utca",
            "Jelenlegi utca", "Hossz\u00fa sz\u00f6vegek", "Felv\u00e1ltva: a sz\u00f6veg r\u00e9szletekben, egyenk\u00e9nt 3 m\u00e1sodpercig.", "CarPlay a MEDIA k\u00e9perny\u0151n",
            "A MEDIA \u00e9s az USB pendrive n\u00e9lk\u00fcl az iPhone sz\u00e1m\u00e1t mutatja \u00e9s vez\u00e9rli.", "N\u00e9zetv\u00e1lt\u00e1s az OK gombbal", "V\u00e1lt az utas\u00edt\u00e1sos t\u00e9rk\u00e9p \u00e9s a csak t\u00e9rk\u00e9p k\u00f6z\u00f6tt.", "Nyomva tart\u00e1s",
            "K\u00e9tszeri megnyom\u00e1s", "T\u00e9rk\u00e9pnagy\u00edt\u00e1s a korm\u00e1nyr\u00f3l", "A korm\u00e1ny nagy\u00edt\u00e1sa az iPhone t\u00e9rk\u00e9p\u00e9t nagy\u00edtja. Apple T\u00e9rk\u00e9pekkel \u00e9s Google T\u00e9rk\u00e9ppel m\u0171k\u00f6dik, Waze-zel nem.", "K\u00e9p k\u00f6zvetlen\u00fcl, \u00e1talak\u00edt\u00e1s n\u00e9lk\u00fcl",
            "A legkisebb terhel\u00e9s a r\u00e1di\u00f3nak. Mag\u00e1t\u00f3l vissza\u00e1ll, ha a k\u00e9p t\u00fal gyakran megszakad.", "K\u00e9p m\u00e1sodpercenk\u00e9nt", "A kevesebb k\u00e9p tehermentes\u00edti a r\u00e1di\u00f3t. Ut\u00e1na \u00fajra csatlakoztatja a CarPlayt.", "A r\u00e1di\u00f3 kijelz\u0151je: m\u00e9retez\u00e9s (%, iOS 26+)",
            "Csak iOS 26-t\u00f3l: t\u00f6bb f\u00e9r a r\u00e1di\u00f3 kijelz\u0151j\u00e9re. Ut\u00e1na a CarPlay \u00fajra csatlakozik.", "CarPlay felk\u00edn\u00e1l\u00e1sa a m\u0171szerfalnak", "T\u00e9rk\u00e9pkiv\u00e1g\u00e1s", "Norm\u00e1l",
            "J\u00e1rm\u0171 k\u00f6z\u00e9pen", "T\u00f6bb t\u00e9rk\u00e9p", "K\u00f6z\u00e9pen, t\u00f6bb", "T\u00f6bb t\u00e9rk\u00e9p +",
            "K\u00f6z\u00e9pen, t\u00f6bb +", "A t\u00e9rk\u00e9p fels\u0151 sz\u00e9le", "Az iPhone e sor al\u00e1 helyezi a t\u00e1bl\u00e1t \u00e9s a kijelz\u00e9seket. A CarPlay ezut\u00e1n \u00fajracsatlakozik.", "A t\u00e9rk\u00e9p als\u00f3 sz\u00e9le",
            "Az iPhone alul ennyi sort hagy szabadon. A CarPlay ezut\u00e1n \u00fajracsatlakozik.", "Norm\u00e1l", "Ford\u00edtott", "Ki",
            "Felv\u00e1ltva", "Egy sor", "C\u00edm \u00e9s el\u0151ad\u00f3 a m\u0171szerfalon", "Az Apple CarPlay sz\u00f6veg helyett.",
            "Bor\u00edt\u00f3 a m\u0171szerfalon", "A forr\u00e1st USB-k\u00e9nt jelenti a m\u0171szerfalnak. C\u00edm \u00e9s el\u0151ad\u00f3 kell hozz\u00e1.", "Nyelv / Language", "Automatikus: a r\u00e1di\u00f3 nyelve.",
            "Be\u00e1ll\u00edt\u00e1sok vissza\u00e1ll\u00edt\u00e1sa", "Minden sort a csomag \u00e9rt\u00e9keire \u00e1ll\u00edt vissza. Ut\u00e1na nyomja meg a Ment\u00e9s gombot.", "Automatikus", "Fel\u00fcl",
            "Balra", "Jobbra", "K\u00f6z\u00e9pen", "A kijelz\u00e9sek helye",
            "Hov\u00e1 teszi az iPhone a kanyarod\u00e1si k\u00e1rty\u00e1t, az \u00e9rkez\u00e9si id\u0151t \u00e9s a t\u00e1bl\u00e1t. Ut\u00e1na a CarPlay \u00fajra csatlakozik.", "R\u00e1di\u00f3 \u00e9s csomag", "HMI-verzi\u00f3", "Skin",
            "V\u00e9d\u0151kapcsol\u00f3", "Kioldott - minden pihen", "Nem oldott ki", "Ny\u00edladatok tov\u00e1bb\u00edtva",
            "Sz\u00e1m az iPhone-r\u00f3l", "Bor\u00edt\u00f3", "Felk\u00edn\u00e1lva a m\u0171szerfalnak", "K\u00e9pf\u00e1jl megvan, nincs felk\u00edn\u00e1lva",
            "Nincs k\u00e9pf\u00e1jl", "Men\u00fchib\u00e1k", "Friss\u00edt\u00e9s", "Napl\u00f3k ment\u00e9se a k\u00e1rty\u00e1ra",
            "Napl\u00f3k ment\u00e9se, hagyja bent a k\u00e1rty\u00e1t.", "Mentve a k\u00e1rty\u00e1ra: logs-from-menu /", "Nem tal\u00e1lhat\u00f3 k\u00e1rtya. Helyezze be a k\u00e1rty\u00e1t, \u00e9s nyomja meg \u00fajra.", "A k\u00e1rtya nem \u00edrhat\u00f3. Hagyja bent, \u00e9s ind\u00edtsa \u00fajra a r\u00e1di\u00f3t.",
            "M\u00f3dos\u00edtva \u00b7 k\u00e9rj\u00fck, mentse", "Csak a r\u00e1di\u00f3 kikapcsol\u00e1s\u00e1ig \u00e9rv\u00e9nyes", "M\u0171szerfal", "A be\u00e1ll\u00edt\u00e1sok nem l\u00e9ptek \u00e9rv\u00e9nybe",
            "Vissza", "Elvet\u00e9s", "Elvet\u00e9s \u00e9s kil\u00e9p\u00e9s", "Szerkeszt\u00e9s folytat\u00e1sa",
            "A ment\u00e9s egy pillanatra \u00fajra csatlakoztatja a CarPlayt, ha egy be\u00e1ll\u00edt\u00e1s ig\u00e9nyli.", "S\u00fag\u00f3", "Inform\u00e1ci\u00f3", "S\u00fag\u00f3",
            "Nincs adat", "Ezen az oldalon nincs s\u00fag\u00f3", "Ki", "Be",
            "Ment\u00e9s", "Jelenlegi v\u00e1laszt\u00e1s", "Be\u00e1ll\u00edt\u00e1sok", "Nem mentett m\u00f3dos\u00edt\u00e1sok"
        };
    }

    private static String[] it() {
        return new String[] {
            "Musica", "Mappa nel quadro strumenti", "Vista, ora di arrivo, posizione delle indicazioni, inquadratura della mappa", "Frecce e testi",
            "Frecce della radio accanto alla mappa e il loro testo", "Brano, copertina, CarPlay nella schermata MEDIA", "Tasti del volante", "Cambiare la vista della mappa, zoom",
            "Immagine e velocit\u00e0", "Percorso dell'immagine, immagini al secondo", "Informazioni", "Stato e versione, niente da impostare",
            "Spento: nessuna mappa, frecce e testi restano. La radio poi ricollega CarPlay.", "Vista della mappa", "Anche con il tasto OK del volante.", "Con indicazioni",
            "Solo mappa", "Colori della mappa", "Automatico: come l'auto (modo giorno/notte, anche in galleria), come la mappa di serie.", "Sempre chiaro",
            "Sempre scuro", "Auto diretta (DSI)", "Prova colori", "Ora di arrivo",
            "Solo nella vista con indicazioni.", "Segnale del limite di velocit\u00e0", "Lo disegna il telefono se la sua app di mappe lo consente. Per auto senza lettura dei segnali.", "Posizione delle indicazioni",
            "Solo nella vista con indicazioni. Waze le mostra sempre in alto.", "La radio ricollega CarPlay dopo il salvataggio.", "Frecce della radio", "Freccia di svolta e distanza, anche senza mappa nel quadro.",
            "Testo della freccia", "Che cosa dice la riga accanto alla freccia.", "Indicazione", "Strada successiva",
            "Strada attuale", "Testi lunghi", "A turno: il testo a parti, 3 secondi ciascuna.", "CarPlay nella schermata MEDIA",
            "MEDIA e USB senza chiavetta mostrano il brano dell'iPhone e lo comandano.", "Cambiare vista con OK", "Passa dalla mappa con indicazioni alla sola mappa.", "Tenere premuto",
            "Premere due volte", "Zoom mappa dal volante", "Lo zoom dal volante ingrandisce la mappa dell'iPhone. Funziona con Apple Mappe e Google Maps, non con Waze.", "Immagine diretta, senza conversione",
            "Minimo carico per la radio. Torna indietro da sola se l'immagine si interrompe troppo spesso.", "Immagini al secondo", "Meno immagini alleggeriscono la radio. Poi ricollega CarPlay.", "Schermo della radio: scala (%, iOS 26+)",
            "Solo da iOS 26: sullo schermo della radio entra di pi\u00f9. Poi CarPlay si ricollega.", "Offrire CarPlay al quadro strumenti", "Inquadratura della mappa", "Normale",
            "Veicolo al centro", "Pi\u00f9 mappa", "Centrato, pi\u00f9", "Pi\u00f9 mappa +",
            "Centrato, pi\u00f9 +", "Bordo superiore della mappa", "L'iPhone colloca il segnale e le indicazioni sotto questa riga. CarPlay si ricollega subito dopo.", "Bordo inferiore della mappa",
            "L'iPhone lascia libere in basso altrettante righe. CarPlay si ricollega subito dopo.", "Normale", "Invertito", "Spento",
            "A turno", "Una riga", "Titolo e artista nel quadro", "Al posto del testo Apple CarPlay.",
            "Copertina nel quadro", "Segnala la sorgente al quadro come USB. Richiede titolo e artista.", "Lingua / Language", "Automatico: la lingua della radio.",
            "Ripristina impostazioni", "Riporta tutte le righe ai valori del pacchetto. Poi premere Salva.", "Automatico", "In alto",
            "A sinistra", "A destra", "Centro", "Posizione delle indicazioni",
            "Dove l'iPhone mette la scheda di svolta, l'ora di arrivo e il segnale. Poi CarPlay si ricollega.", "Radio e pacchetto", "Versione HMI", "Skin",
            "Interruttore di protezione", "Scattato - tutto fermo", "Non scattato", "Dati delle frecce trasmessi",
            "Brano dall'iPhone", "Copertina", "Offerta al quadro", "File immagine presente, non offerto",
            "Nessun file immagine", "Errori del menu", "Aggiorna", "Salva i log sulla scheda",
            "Salvataggio dei log, lasciare la scheda inserita.", "Salvato sulla scheda: logs-from-menu /", "Nessuna scheda trovata. Inserire la scheda e premere di nuovo.", "Impossibile scrivere sulla scheda. Lasciarla inserita e riavviare la radio.",
            "Modificato \u00b7 salvare", "Vale solo finch\u00e9 la radio non viene spenta", "Quadro", "Le impostazioni non sono state applicate",
            "Indietro", "Annulla", "Annulla ed esci", "Continua a modificare",
            "Salva ricollega CarPlay per un momento se un'impostazione lo richiede.", "Aiuto", "Informazioni", "Aiuto",
            "Nessun dato", "Nessun aiuto in questa pagina", "Spento", "Acceso",
            "Salva", "Selezione attuale", "Impostazioni", "Modifiche non salvate"
        };
    }

    private static String[] lt() {
        return new String[] {
            "Muzika", "\u017dem\u0117lapis prietais\u0173 skydelyje", "Vaizdas, atvykimo laikas, nurodym\u0173 vieta, \u017eem\u0117lapio i\u0161karpa", "Rodykl\u0117s ir tekstai",
            "Radijo rodykl\u0117s \u0161alia \u017eem\u0117lapio ir j\u0173 tekstas", "K\u016brinys, vir\u0161elis, CarPlay MEDIA ekrane", "Vairo mygtukai", "\u017dem\u0117lapio vaizdo keitimas, mastelis",
            "Vaizdas ir greitis", "Vaizdo kelias, vaizd\u0173 per sekund\u0119", "Informacija", "B\u016bsena ir versija, n\u0117ra k\u0105 nustatyti",
            "I\u0161jungta: \u017eem\u0117lapio n\u0117ra, rodykl\u0117s ir tekstai lieka. Po to radijas v\u0117l prijungia CarPlay.", "\u017dem\u0117lapio vaizdas", "Taip pat vairo mygtuku OK.", "Su nurodymais",
            "Tik \u017eem\u0117lapis", "\u017dem\u0117lapio spalvos", "Automati\u0161kai: kaip automobilis (dienos/nakties re\u017eimas, taip pat tunelyje), kaip gamyklinis \u017eem\u0117lapis.", "Visada \u0161viesus",
            "Visada tamsus", "Automobilis tiesiogiai (DSI)", "Spalv\u0173 testas", "Atvykimo laikas",
            "Tik vaizde su nurodymais.", "Grei\u010dio apribojimo \u017eenklas", "J\u012f pie\u0161ia telefonas, jei \u017eem\u0117lapi\u0173 programa tai moka. Automobiliams be \u017eenkl\u0173 atpa\u017einimo.", "Nurodym\u0173 vieta",
            "Tik vaizde su nurodymais. Waze juos visada rodo vir\u0161uje.", "I\u0161saugojus radijas v\u0117l prijungia CarPlay.", "Radijo rodykl\u0117s", "Pos\u016bkio rodykl\u0117 ir atstumas, taip pat be \u017eem\u0117lapio skydelyje.",
            "Tekstas prie rodykl\u0117s", "K\u0105 rodo eilut\u0117 \u0161alia rodykl\u0117s.", "Nurodymas", "Kita gatv\u0117",
            "Dabartin\u0117 gatv\u0117", "Ilgi tekstai", "Pakaitomis: tekstas dalimis, kiekviena po 3 sekundes.", "CarPlay MEDIA ekrane",
            "MEDIA ir USB be atmintuko rodo iPhone k\u016brin\u012f ir j\u012f valdo.", "Vaizdo keitimas mygtuku OK", "Perjungia \u017eem\u0117lap\u012f su nurodymais ir tik \u017eem\u0117lap\u012f.", "Laikyti",
            "Paspausti du kartus", "\u017dem\u0117lapio mastelis nuo vairo", "Vairo mastelio valdymas kei\u010dia iPhone \u017eem\u0117lapio mastel\u012f. Veikia su Apple Maps ir Google Maps, ne su Waze.", "Vaizdas tiesiogiai, be keitimo",
            "Ma\u017eiausia apkrova radijui. Gr\u012f\u017eta pats, jei vaizdas per da\u017enai nutr\u016bksta.", "Vaizd\u0173 per sekund\u0119", "Ma\u017eiau vaizd\u0173 palengvina radij\u0105. Po to jis v\u0117l prijungia CarPlay.", "Radijo ekranas: mastelis (%, iOS 26+)",
            "Tik nuo iOS 26: radijo ekrane telpa daugiau. Po to CarPlay prisijungia i\u0161 naujo.", "Si\u016blyti CarPlay prietais\u0173 skydeliui", "\u017dem\u0117lapio i\u0161karpa", "\u012eprastas",
            "Automobilis centre", "Daugiau \u017eem\u0117lapio", "Centre, daugiau", "Daugiau \u017eem\u0117lapio +",
            "Centre, daugiau +", "Vir\u0161utinis \u017eem\u0117lapio kra\u0161tas", "iPhone \u017eenkl\u0105 ir rodmenis deda \u017eemiau \u0161ios eilut\u0117s. Po to CarPlay prisijungia i\u0161 naujo.", "Apatinis \u017eem\u0117lapio kra\u0161tas",
            "iPhone apa\u010dioje palieka tiek laisv\u0173 eilu\u010di\u0173. Po to CarPlay prisijungia i\u0161 naujo.", "\u012eprastas", "Atvirk\u0161\u010diai", "I\u0161jungta",
            "Pakaitomis", "Viena eilut\u0117", "Pavadinimas ir atlik\u0117jas skydelyje", "Vietoj teksto Apple CarPlay.",
            "Vir\u0161elis skydelyje", "Prane\u0161a skydeliui \u0161altin\u012f kaip USB. Reikia pavadinimo ir atlik\u0117jo.", "Kalba / Language", "Automati\u0161kai: radijo kalba.",
            "Atkurti nustatymus", "Gr\u0105\u017eina visas eilutes \u012f paketo reik\u0161mes. Tada paspauskite I\u0161saugoti.", "Automati\u0161kai", "Vir\u0161uje",
            "Kair\u0117je", "De\u0161in\u0117je", "Viduryje", "Rodmen\u0173 vieta",
            "Kur iPhone deda pos\u016bkio kortel\u0119, atvykimo laik\u0105 ir \u017eenkl\u0105. Po to CarPlay prisijungia i\u0161 naujo.", "Radijas ir paketas", "HMI versija", "Skin",
            "Apsauginis jungiklis", "Suveik\u0117 - viskas sustabdyta", "Nesuveik\u0117", "Rodykli\u0173 duomenys perduoti",
            "K\u016brinys i\u0161 iPhone", "Vir\u0161elis", "Pasi\u016blytas skydeliui", "Vaizdo failas yra, nepasi\u016blytas",
            "N\u0117ra vaizdo failo", "Meniu klaidos", "Atnaujinti", "I\u0161saugoti \u017eurnalus kortel\u0117je",
            "\u017durnalai saugomi, palikite kortel\u0119 \u012fd\u0117t\u0105.", "I\u0161saugota kortel\u0117je: logs-from-menu /", "Kortel\u0117 nerasta. \u012ed\u0117kite kortel\u0119 ir paspauskite dar kart\u0105.", "\u012e kortel\u0119 ra\u0161yti negalima. Palikite j\u0105 \u012fd\u0117t\u0105 ir paleiskite radij\u0105 i\u0161 naujo.",
            "Pakeista \u00b7 i\u0161saugokite", "Veikia tik iki radijo i\u0161jungimo", "Skydelis", "Nustatymai nebuvo pritaikyti",
            "Atgal", "Atmesti", "Atmesti ir i\u0161eiti", "T\u0119sti redagavim\u0105",
            "I\u0161saugojimas trumpam v\u0117l prijungia CarPlay, jei to reikia nustatymui.", "\u017dinynas", "Informacija", "\u017dinynas",
            "N\u0117ra duomen\u0173", "\u0160iame puslapyje \u017einyno n\u0117ra", "I\u0161jungta", "\u012ejungta",
            "I\u0161saugoti", "Dabartinis pasirinkimas", "Nustatymai", "Nei\u0161saugoti pakeitimai"
        };
    }

    private static String[] lv() {
        return new String[] {
            "M\u016bzika", "Karte instrumentu panel\u012b", "Skats, iera\u0161an\u0101s laiks, nor\u0101\u017eu vieta, kartes izgriezums", "Bultas un teksti",
            "Radio bultas blakus kartei un to teksts", "Dziesma, v\u0101ci\u0146\u0161, CarPlay MEDIA ekr\u0101n\u0101", "St\u016bres tausti\u0146i", "Kartes skata mai\u0146a, t\u0101lummai\u0146a",
            "Att\u0113ls un \u0101trums", "Att\u0113la ce\u013c\u0161, att\u0113li sekund\u0113", "Inform\u0101cija", "St\u0101voklis un versija, nav ko iestat\u012bt",
            "Izsl\u0113gts: kartes nav, bultas un teksti paliek. Radio p\u0113c tam atkal pievieno CarPlay.", "Kartes skats", "Ar\u012b ar st\u016bres tausti\u0146u OK.", "Ar nor\u0101d\u0113m",
            "Tikai karte", "Kartes kr\u0101sas", "Autom\u0101tiski: k\u0101 auto (dienas/nakts re\u017e\u012bms, ar\u012b tunel\u012b), k\u0101 r\u016bpn\u012bcas karte.", "Vienm\u0113r gai\u0161s",
            "Vienm\u0113r tum\u0161s", "Auto tie\u0161i (DSI)", "Kr\u0101su tests", "Iera\u0161an\u0101s laiks",
            "Tikai skat\u0101 ar nor\u0101d\u0113m.", "\u0100truma ierobe\u017eojuma z\u012bme", "To z\u012bm\u0113 t\u0101lrunis, ja kar\u0161u lietotne to prot. Auto bez z\u012bmju atpaz\u012b\u0161anas.", "Nor\u0101\u017eu vieta",
            "Tikai skat\u0101 ar nor\u0101d\u0113m. Waze t\u0101s vienm\u0113r r\u0101da aug\u0161\u0101.", "Radio p\u0113c saglab\u0101\u0161anas atkal pievieno CarPlay.", "Radio bultas", "Pagrieziena bulta un att\u0101lums, ar\u012b bez kartes panel\u012b.",
            "Teksts pie bultas", "Ko r\u0101da rinda blakus bultai.", "Nor\u0101de", "N\u0101kam\u0101 iela",
            "Pa\u0161reiz\u0113j\u0101 iela", "Gari teksti", "P\u0101rmai\u0146us: teksts pa da\u013c\u0101m, katra 3 sekundes.", "CarPlay MEDIA ekr\u0101n\u0101",
            "MEDIA un USB bez zibatmi\u0146as r\u0101da iPhone dziesmu un vada to.", "Skata mai\u0146a ar OK", "P\u0101rsl\u0113dz starp karti ar nor\u0101d\u0113m un tikai karti.", "Tur\u0113t",
            "Nospiest divreiz", "Kartes t\u0101lummai\u0146a no st\u016bres", "T\u0101lummai\u0146a no st\u016bres tuvina iPhone karti. Darbojas ar Apple Maps un Google Maps, ne ar Waze.", "Att\u0113ls tie\u0161i, bez p\u0101rveido\u0161anas",
            "Maz\u0101k\u0101 slodze radio. Atgrie\u017eas pats, ja att\u0113ls p\u0101rtr\u016bkst p\u0101r\u0101k bie\u017ei.", "Att\u0113li sekund\u0113", "Maz\u0101k att\u0113lu atslogo radio. P\u0113c tam tas atkal pievieno CarPlay.", "Radio ekr\u0101ns: m\u0113rogs (%, iOS 26+)",
            "Tikai no iOS 26: radio ekr\u0101n\u0101 ietilpst vair\u0101k. P\u0113c tam CarPlay savienojas no jauna.", "Pied\u0101v\u0101t CarPlay instrumentu panelim", "Kartes izgriezums", "Parasts",
            "Auto centr\u0101", "Vair\u0101k kartes", "Centr\u0101, vair\u0101k", "Vair\u0101k kartes +",
            "Centr\u0101, vair\u0101k +", "Kartes aug\u0161\u0113j\u0101 mala", "iPhone novieto z\u012bmi un r\u0101d\u012bjumus zem \u0161\u012bs rindas. P\u0113c tam CarPlay savienojas no jauna.", "Kartes apak\u0161\u0113j\u0101 mala",
            "iPhone apak\u0161\u0101 atst\u0101j tik daudz br\u012bvu rindu. P\u0113c tam CarPlay savienojas no jauna.", "Parasts", "Apgriezts", "Izsl\u0113gts",
            "P\u0101rmai\u0146us", "Viena rinda", "Nosaukums un izpild\u012bt\u0101js panel\u012b", "Teksta Apple CarPlay viet\u0101.",
            "V\u0101ci\u0146\u0161 panel\u012b", "Pazi\u0146o panelim avotu k\u0101 USB. Vajadz\u012bgs nosaukums un izpild\u012bt\u0101js.", "Valoda / Language", "Autom\u0101tiski: radio valoda.",
            "Atiestat\u012bt iestat\u012bjumus", "Atjauno visas rindas uz pakotnes v\u0113rt\u012bb\u0101m. P\u0113c tam nospiediet Saglab\u0101t.", "Autom\u0101tiski", "Aug\u0161\u0101",
            "Pa kreisi", "Pa labi", "Vid\u016b", "R\u0101d\u012bjumu novietojums",
            "Kur iPhone novieto pagrieziena kart\u012bti, iera\u0161an\u0101s laiku un z\u012bmi. P\u0113c tam CarPlay savienojas no jauna.", "Radio un pakotne", "HMI versija", "Skin",
            "Aizsargsl\u0113dzis", "Nostr\u0101d\u0101jis - viss aptur\u0113ts", "Nav nostr\u0101d\u0101jis", "Bultu dati nodoti",
            "Dziesma no iPhone", "V\u0101ci\u0146\u0161", "Pied\u0101v\u0101ts panelim", "Att\u0113la fails ir, nav pied\u0101v\u0101ts",
            "Nav att\u0113la faila", "Izv\u0113lnes k\u013c\u016bdas", "Atsvaidzin\u0101t", "Saglab\u0101t \u017eurn\u0101lus kart\u0113",
            "Saglab\u0101 \u017eurn\u0101lus, atst\u0101jiet karti ievietotu.", "Saglab\u0101ts kart\u0113: logs-from-menu /", "Karte nav atrasta. Ievietojiet karti un nospiediet v\u0113lreiz.", "Kart\u0113 nevar ierakst\u012bt. Atst\u0101jiet to ievietotu un restart\u0113jiet radio.",
            "Main\u012bts \u00b7 l\u016bdzu, saglab\u0101jiet", "Darbojas tikai l\u012bdz radio izsl\u0113g\u0161anai", "Panelis", "Iestat\u012bjumi netika lietoti",
            "Atpaka\u013c", "Atmest", "Atmest un iziet", "Turpin\u0101t redi\u0123\u0113t",
            "Saglab\u0101\u0161ana uz br\u012bdi atkal pievieno CarPlay, ja iestat\u012bjums to prasa.", "Pal\u012bdz\u012bba", "Inform\u0101cija", "Pal\u012bdz\u012bba",
            "Nav datu", "\u0160aj\u0101 lap\u0101 nav pal\u012bdz\u012bbas", "Izsl\u0113gts", "Iesl\u0113gts",
            "Saglab\u0101t", "Pa\u0161reiz\u0113j\u0101 izv\u0113le", "Iestat\u012bjumi", "Nesaglab\u0101tas izmai\u0146as"
        };
    }

    private static String[] nl() {
        return new String[] {
            "Muziek", "Kaart in het instrumentenpaneel", "Weergave, aankomsttijd, plaats van de aanwijzingen, kaartuitsnede", "Pijlen en teksten",
            "Pijlen van de radio naast de kaart en hun tekst", "Nummer, hoes, CarPlay op het MEDIA-scherm", "Stuurwieltoetsen", "Kaartweergave wisselen, zoom",
            "Beeld en snelheid", "Weg van het beeld, beelden per seconde", "Informatie", "Toestand en versie, niets in te stellen",
            "Uit: geen kaart, pijlen en teksten blijven. De radio verbindt CarPlay daarna opnieuw.", "Kaartweergave", "Ook met de OK-toets op het stuur.", "Met aanwijzingen",
            "Alleen kaart", "Kaartkleuren", "Automatisch: zoals de auto (dag/nacht-design, ook in een tunnel), zoals de fabriekskaart.", "Altijd licht",
            "Altijd donker", "Auto direct (DSI)", "Kleurentest", "Aankomsttijd",
            "Alleen in de weergave met aanwijzingen.", "Snelheidsbord", "Getekend door de telefoon als de kaart-app dat kan. Voor auto's zonder bordherkenning.", "Plaats van de aanwijzingen",
            "Alleen in de weergave met aanwijzingen. Waze toont ze altijd bovenaan.", "De radio verbindt CarPlay opnieuw na Opslaan.", "Pijlen van de radio", "Afslagpijl en afstand, ook zonder kaart in het paneel.",
            "Tekst bij de pijl", "Wat de regel naast de pijl zegt.", "Aanwijzing", "Volgende straat",
            "Huidige straat", "Lange teksten", "Afwisselend: de tekst in delen, elk 3 seconden.", "CarPlay op het MEDIA-scherm",
            "MEDIA en USB zonder stick tonen het nummer van de iPhone en bedienen het.", "Weergave wisselen met OK", "Wisselt tussen de kaart met aanwijzingen en alleen de kaart.", "Vasthouden",
            "Twee keer drukken", "Kaartzoom op het stuur", "De zoom op het stuur zoomt de kaart van de iPhone. Werkt met Apple Kaarten en Google Maps, niet met Waze.", "Beeld direct, zonder omzetting",
            "Minste belasting voor de radio. Gaat vanzelf terug als het beeld te vaak wegvalt.", "Beelden per seconde", "Minder beelden ontlasten de radio. Daarna verbindt hij CarPlay opnieuw.", "Scherm van de radio: schaal (%, iOS 26+)",
            "Alleen vanaf iOS 26: er past meer op het scherm van de radio. Daarna verbindt CarPlay opnieuw.", "CarPlay aan het paneel aanbieden", "Kaartuitsnede", "Normaal",
            "Auto in het midden", "Meer kaart", "Midden, meer", "Meer kaart +",
            "Midden, meer +", "Bovenrand van de kaart", "De iPhone plaatst bord en gegevens onder deze regel. CarPlay verbindt daarna opnieuw.", "Onderrand van de kaart",
            "De iPhone laat onderaan zoveel regels vrij. CarPlay verbindt daarna opnieuw.", "Normaal", "Omgekeerd", "Uit",
            "Afwisselend", "E\u00e9n regel", "Titel en artiest in het paneel", "In plaats van de tekst Apple CarPlay.",
            "Hoes in het paneel", "Meldt de bron aan het paneel als USB. Heeft titel en artiest nodig.", "Taal / Language", "Automatisch: de taal van de radio.",
            "Instellingen herstellen", "Zet alle regels terug op de waarden van het pakket. Druk daarna op Opslaan.", "Automatisch", "Boven",
            "Links", "Rechts", "Midden", "Positie van de aanwijzingen",
            "Waar de iPhone de afslagkaart, de aankomsttijd en het bord plaatst. Daarna verbindt CarPlay opnieuw.", "Radio en pakket", "HMI-versie", "Skin",
            "Beveiligingsschakelaar", "Geactiveerd - alles rust", "Niet geactiveerd", "Pijlgegevens doorgegeven",
            "Nummer van de iPhone", "Hoes", "Aangeboden aan het paneel", "Beeldbestand aanwezig, niet aangeboden",
            "Geen beeldbestand", "Menufouten", "Vernieuwen", "Logs op kaart opslaan",
            "Logs worden opgeslagen, laat de kaart zitten.", "Opgeslagen op de kaart: logs-from-menu /", "Geen kaart gevonden. Plaats de kaart en druk opnieuw.", "De kaart kan niet worden beschreven. Laat hem zitten en herstart de radio.",
            "Gewijzigd \u00b7 graag opslaan", "Werkt alleen tot de radio wordt uitgeschakeld", "Paneel", "Instellingen zijn niet toegepast",
            "Terug", "Verwerpen", "Verwerpen en afsluiten", "Verder bewerken",
            "Opslaan verbindt CarPlay even opnieuw als een instelling dat vereist.", "Help", "Informatie", "Help",
            "Geen gegevens", "Geen hulp op deze pagina", "Uit", "Aan",
            "Opslaan", "Huidige keuze", "Instellingen", "Niet-opgeslagen wijzigingen"
        };
    }

    private static String[] no() {
        return new String[] {
            "Musikk", "Kart i instrumentpanelet", "Visning, ankomsttid, plassering av anvisningene, kartutsnitt", "Piler og tekster",
            "Radioens piler ved siden av kartet og teksten deres", "Spor, omslag, CarPlay p\u00e5 MEDIA-skjermen", "Rattknapper", "Bytt kartvisning, zoom",
            "Bilde og hastighet", "Bildets vei, bilder per sekund", "Informasjon", "Tilstand og versjon, ingenting \u00e5 stille inn",
            "Av: ikke noe kart, piler og tekster blir. Radioen kobler til CarPlay igjen etterp\u00e5.", "Kartvisning", "Ogs\u00e5 med OK-knappen p\u00e5 rattet.", "Med anvisninger",
            "Bare kart", "Kartfarger", "Automatisk: som bilen (dag/natt-design, ogs\u00e5 i tunnel), som fabrikkartet.", "Alltid lyst",
            "Alltid m\u00f8rkt", "Bil direkte (DSI)", "Fargetest", "Ankomsttid",
            "Bare i visningen med anvisninger.", "Fartsgrenseskilt", "Tegnes av telefonen hvis kartappen kan det. For biler uten skiltgjenkjenning.", "Plassering av anvisningene",
            "Bare i visningen med anvisninger. Waze viser dem alltid \u00f8verst.", "Radioen kobler til CarPlay igjen etter Lagre.", "Radioens piler", "Svingpil og avstand, ogs\u00e5 uten kartet i panelet.",
            "Tekst ved pilen", "Hva linjen ved siden av pilen viser.", "Anvisning", "Neste gate",
            "Gjeldende gate", "Lange tekster", "Vekselvis: teksten i deler, 3 sekunder hver.", "CarPlay p\u00e5 MEDIA-skjermen",
            "MEDIA og USB uten minnepinne viser sporet fra iPhone og styrer det.", "Bytt visning med OK", "Veksler mellom kartet med anvisninger og bare kartet.", "Hold",
            "Trykk to ganger", "Kartzoom fra rattet", "Zoom fra rattet zoomer kartet p\u00e5 iPhone. Virker med Apple Kart og Google Maps, ikke med Waze.", "Bilde direkte, uten omforming",
            "Minst belastning for radioen. G\u00e5r tilbake av seg selv hvis bildet brytes for ofte.", "Bilder per sekund", "F\u00e6rre bilder avlaster radioen. Den kobler til CarPlay igjen etterp\u00e5.", "Radioens skjerm: skalering (%, iOS 26+)",
            "Bare fra iOS 26: det blir plass til mer p\u00e5 radioens skjerm. Deretter kobler CarPlay til p\u00e5 nytt.", "Tilby CarPlay til panelet", "Kartutsnitt", "Normal",
            "Bilen i midten", "Mer kart", "Midten, mer", "Mer kart +",
            "Midten, mer +", "\u00d8vre kant av kartet", "iPhone plasserer skilt og opplysninger under denne linjen. CarPlay kobler til p\u00e5 nytt etterp\u00e5.", "Nedre kant av kartet",
            "iPhone holder s\u00e5 mange linjer fri nederst. CarPlay kobler til p\u00e5 nytt etterp\u00e5.", "Normal", "Omvendt", "Av",
            "Vekselvis", "\u00c9n linje", "Tittel og artist i panelet", "I stedet for teksten Apple CarPlay.",
            "Omslag i panelet", "Melder kilden til panelet som USB. Krever tittel og artist.", "Spr\u00e5k / Language", "Automatisk: spr\u00e5ket til radioen.",
            "Tilbakestill innstillinger", "Setter alle linjer tilbake til pakkens verdier. Trykk deretter p\u00e5 Lagre.", "Automatisk", "\u00d8verst",
            "Venstre", "H\u00f8yre", "Midten", "Visningenes plassering",
            "Hvor iPhone plasserer svingkortet, ankomsttiden og skiltet. Deretter kobler CarPlay til p\u00e5 nytt.", "Radio og pakke", "HMI-versjon", "Skin",
            "Vernebryter", "Utl\u00f8st - alt hviler", "Ikke utl\u00f8st", "Pildata sendt videre",
            "Spor fra iPhone", "Omslag", "Tilbudt til panelet", "Bildefil finnes, ikke tilbudt",
            "Ingen bildefil", "Menyfeil", "Oppdater", "Lagre logger p\u00e5 kortet",
            "Lagrer loggene, la kortet st\u00e5 i.", "Lagret p\u00e5 kortet: logs-from-menu /", "Fant ikke noe kort. Sett inn kortet og trykk igjen.", "Kortet kan ikke skrives. La det st\u00e5 i og start radioen p\u00e5 nytt.",
            "Endret \u00b7 lagre", "Virker bare til radioen sl\u00e5s av", "Panel", "Innstillingene ble ikke tatt i bruk",
            "Tilbake", "Forkast", "Forkast og avslutt", "Rediger videre",
            "Lagre kobler til CarPlay igjen et \u00f8yeblikk hvis en innstilling krever det.", "Hjelp", "Informasjon", "Hjelp",
            "Ingen data", "Ingen hjelp p\u00e5 denne siden", "Av", "P\u00e5",
            "Lagre", "Gjeldende valg", "Innstillinger", "Ulagrede endringer"
        };
    }

    private static String[] pt() {
        return new String[] {
            "M\u00fasica", "Mapa no painel", "Vista, hora de chegada, posi\u00e7\u00e3o das instru\u00e7\u00f5es, enquadramento do mapa", "Setas e textos",
            "Setas do r\u00e1dio ao lado do mapa e o seu texto", "Faixa, capa, CarPlay no ecr\u00e3 MEDIA", "Teclas do volante", "Mudar a vista do mapa, zoom",
            "Imagem e velocidade", "Caminho da imagem, imagens por segundo", "Informa\u00e7\u00e3o", "Estado e vers\u00e3o, nada a ajustar",
            "Desligado: sem mapa, as setas e os textos ficam. O r\u00e1dio volta a ligar o CarPlay depois.", "Vista do mapa", "Tamb\u00e9m com a tecla OK do volante.", "Com instru\u00e7\u00f5es",
            "S\u00f3 mapa", "Cores do mapa", "Autom\u00e1tico: como o carro (modo dia/noite, tamb\u00e9m em t\u00fanel), como o mapa de f\u00e1brica.", "Sempre claro",
            "Sempre escuro", "Carro direto (DSI)", "Teste de cores", "Hora de chegada",
            "S\u00f3 na vista com instru\u00e7\u00f5es.", "Sinal de limite de velocidade", "Desenhado pelo telefone se a app de mapas o permitir. Para carros sem leitura de sinais.", "Posi\u00e7\u00e3o das instru\u00e7\u00f5es",
            "S\u00f3 na vista com instru\u00e7\u00f5es. O Waze mostra-as sempre em cima.", "O r\u00e1dio volta a ligar o CarPlay depois de guardar.", "Setas do r\u00e1dio", "Seta de viragem e dist\u00e2ncia, tamb\u00e9m sem o mapa no painel.",
            "Texto da seta", "O que diz a linha ao lado da seta.", "Instru\u00e7\u00e3o", "Rua seguinte",
            "Rua atual", "Textos longos", "Alternado: o texto por partes, 3 segundos cada.", "CarPlay no ecr\u00e3 MEDIA",
            "MEDIA e USB sem pen mostram a faixa do iPhone e controlam-na.", "Mudar a vista com OK", "Alterna entre o mapa com instru\u00e7\u00f5es e s\u00f3 o mapa.", "Manter premido",
            "Premir duas vezes", "Zoom do mapa no volante", "O zoom do volante amplia o mapa do iPhone. Funciona com Apple Mapas e Google Maps, n\u00e3o com Waze.", "Imagem direta, sem convers\u00e3o",
            "Menor carga para o r\u00e1dio. Volta sozinho se a imagem falhar demasiadas vezes.", "Imagens por segundo", "Menos imagens aliviam o r\u00e1dio. Depois volta a ligar o CarPlay.", "Ecr\u00e3 do r\u00e1dio: escala (%, iOS 26+)",
            "S\u00f3 a partir do iOS 26: cabe mais no ecr\u00e3 do r\u00e1dio. Depois o CarPlay volta a ligar.", "Oferecer CarPlay ao painel", "Enquadramento do mapa", "Normal",
            "Ve\u00edculo centrado", "Mais mapa", "Centrado, mais", "Mais mapa +",
            "Centrado, mais +", "Margem superior do mapa", "O iPhone coloca o sinal e as indica\u00e7\u00f5es abaixo desta linha. O CarPlay volta a ligar-se depois.", "Margem inferior do mapa",
            "O iPhone deixa este n\u00famero de linhas livres em baixo. O CarPlay volta a ligar-se depois.", "Normal", "Invertido", "Desligado",
            "Alternado", "Uma linha", "T\u00edtulo e artista no painel", "Em vez do texto Apple CarPlay.",
            "Capa no painel", "Indica a fonte ao painel como USB. Precisa de t\u00edtulo e artista.", "Idioma / Language", "Autom\u00e1tico: o idioma do r\u00e1dio.",
            "Repor defini\u00e7\u00f5es", "Rep\u00f5e todas as linhas nos valores do pacote. Depois prima Guardar.", "Autom\u00e1tico", "Em cima",
            "Esquerda", "Direita", "Centro", "Posi\u00e7\u00e3o das indica\u00e7\u00f5es",
            "Onde o iPhone coloca o cart\u00e3o de viragem, a hora de chegada e o sinal. Depois o CarPlay volta a ligar.", "R\u00e1dio e pacote", "Vers\u00e3o HMI", "Skin",
            "Interruptor de prote\u00e7\u00e3o", "Disparado - tudo em repouso", "N\u00e3o disparado", "Dados das setas transmitidos",
            "Faixa do iPhone", "Capa", "Oferecida ao painel", "Ficheiro de imagem presente, n\u00e3o oferecido",
            "Sem ficheiro de imagem", "Falhas do menu", "Atualizar", "Guardar registos no cart\u00e3o",
            "A guardar os registos, deixe o cart\u00e3o inserido.", "Guardado no cart\u00e3o: logs-from-menu /", "Nenhum cart\u00e3o encontrado. Insira o cart\u00e3o e prima de novo.", "N\u00e3o \u00e9 poss\u00edvel escrever no cart\u00e3o. Deixe-o inserido e reinicie o r\u00e1dio.",
            "Alterado \u00b7 guarde, por favor", "S\u00f3 vale at\u00e9 o r\u00e1dio ser desligado", "Painel", "As defini\u00e7\u00f5es n\u00e3o foram aplicadas",
            "Voltar", "Rejeitar", "Rejeitar e sair", "Continuar a editar",
            "Guardar volta a ligar o CarPlay por um momento se uma defini\u00e7\u00e3o o exigir.", "Ajuda", "Informa\u00e7\u00e3o", "Ajuda",
            "Sem dados", "Sem ajuda nesta p\u00e1gina", "Desligado", "Ligado",
            "Guardar", "Sele\u00e7\u00e3o atual", "Defini\u00e7\u00f5es", "Altera\u00e7\u00f5es n\u00e3o guardadas"
        };
    }

    private static String[] ro() {
        return new String[] {
            "Muzic\u0103", "Hart\u0103 \u00een bord", "Vedere, ora sosirii, locul indica\u021biilor, decupajul h\u0103r\u021bii", "S\u0103ge\u021bi \u0219i texte",
            "S\u0103ge\u021bile radioului l\u00e2ng\u0103 hart\u0103 \u0219i textul lor", "Pies\u0103, copert\u0103, CarPlay pe ecranul MEDIA", "Tastele de pe volan", "Schimb\u0103 vederea h\u0103r\u021bii, zoom",
            "Imagine \u0219i vitez\u0103", "Calea imaginii, imagini pe secund\u0103", "Informa\u021bii", "Stare \u0219i versiune, nimic de setat",
            "Oprit: f\u0103r\u0103 hart\u0103, s\u0103ge\u021bile \u0219i textele r\u0103m\u00e2n. Radioul reconecteaz\u0103 apoi CarPlay.", "Vederea h\u0103r\u021bii", "\u0218i cu tasta OK de pe volan.", "Cu indica\u021bii",
            "Doar hart\u0103", "Culorile h\u0103r\u021bii", "Automat: ca ma\u0219ina (mod zi/noapte, \u0219i \u00een tunel), ca harta din fabric\u0103.", "Mereu luminos",
            "Mereu \u00eentunecat", "Ma\u0219in\u0103 direct (DSI)", "Test de culori", "Ora sosirii",
            "Doar \u00een vederea cu indica\u021bii.", "Semn de limit\u0103 de vitez\u0103", "Desenat de telefon dac\u0103 aplica\u021bia de h\u0103r\u021bi poate. Pentru ma\u0219ini f\u0103r\u0103 recunoa\u0219terea semnelor.", "Locul indica\u021biilor",
            "Doar \u00een vederea cu indica\u021bii. Waze le arat\u0103 mereu sus.", "Radioul reconecteaz\u0103 CarPlay dup\u0103 salvare.", "S\u0103ge\u021bile radioului", "S\u0103geat\u0103 de viraj \u0219i distan\u021b\u0103, \u0219i f\u0103r\u0103 hart\u0103 \u00een bord.",
            "Textul s\u0103ge\u021bii", "Ce spune r\u00e2ndul de l\u00e2ng\u0103 s\u0103geat\u0103.", "Indica\u021bie", "Strada urm\u0103toare",
            "Strada curent\u0103", "Texte lungi", "Pe r\u00e2nd: textul \u00een p\u0103r\u021bi, c\u00e2te 3 secunde.", "CarPlay pe ecranul MEDIA",
            "MEDIA \u0219i USB f\u0103r\u0103 stick arat\u0103 piesa de pe iPhone \u0219i o controleaz\u0103.", "Schimb\u0103 vederea cu OK", "Comut\u0103 \u00eentre harta cu indica\u021bii \u0219i doar hart\u0103.", "\u021aine ap\u0103sat",
            "Apas\u0103 de dou\u0103 ori", "Zoom hart\u0103 de pe volan", "Zoomul de pe volan m\u0103re\u0219te harta iPhone-ului. Func\u021bioneaz\u0103 cu Apple Maps \u0219i Google Maps, nu cu Waze.", "Imagine direct\u0103, f\u0103r\u0103 conversie",
            "Cea mai mic\u0103 sarcin\u0103 pentru radio. Revine singur dac\u0103 imaginea se \u00eentrerupe prea des.", "Imagini pe secund\u0103", "Mai pu\u021bine imagini u\u0219ureaz\u0103 radioul. Apoi reconecteaz\u0103 CarPlay.", "Ecranul radioului: scar\u0103 (%, iOS 26+)",
            "Doar de la iOS 26: pe ecranul radioului \u00eencape mai mult. Apoi CarPlay se reconecteaz\u0103.", "Ofer\u0103 CarPlay bordului", "Decupajul h\u0103r\u021bii", "Normal",
            "Vehicul centrat", "Mai mult\u0103 hart\u0103", "Centrat, mai mult", "Mai mult\u0103 hart\u0103 +",
            "Centrat, mai mult +", "Marginea de sus a h\u0103r\u021bii", "iPhone-ul a\u0219az\u0103 indicatorul \u0219i datele sub acest r\u00e2nd. CarPlay se reconecteaz\u0103 apoi.", "Marginea de jos a h\u0103r\u021bii",
            "iPhone-ul las\u0103 at\u00e2tea r\u00e2nduri libere jos. CarPlay se reconecteaz\u0103 apoi.", "Normal", "Inversat", "Oprit",
            "Pe r\u00e2nd", "Un r\u00e2nd", "Titlu \u0219i artist \u00een bord", "\u00cen locul textului Apple CarPlay.",
            "Copert\u0103 \u00een bord", "Anun\u021b\u0103 sursa c\u0103tre bord ca USB. Necesit\u0103 titlu \u0219i artist.", "Limb\u0103 / Language", "Automat: limba radioului.",
            "Resetare set\u0103ri", "Readuce toate r\u00e2ndurile la valorile pachetului. Apoi ap\u0103sa\u021bi Salvare.", "Automat", "Sus",
            "St\u00e2nga", "Dreapta", "Centru", "Pozi\u021bia indica\u021biilor",
            "Unde pune iPhone-ul cardul de viraj, ora sosirii \u0219i indicatorul. Apoi CarPlay se reconecteaz\u0103.", "Radio \u0219i pachet", "Versiune HMI", "Skin",
            "Comutator de protec\u021bie", "Declan\u0219at - totul \u00een repaus", "Nedeclan\u0219at", "Date s\u0103ge\u021bi transmise",
            "Pies\u0103 de pe iPhone", "Copert\u0103", "Oferit\u0103 bordului", "Fi\u0219ier imagine prezent, neoferit",
            "F\u0103r\u0103 fi\u0219ier imagine", "Erori de meniu", "Re\u00eemprosp\u0103teaz\u0103", "Salveaz\u0103 jurnalele pe card",
            "Se salveaz\u0103 jurnalele, l\u0103sa\u021bi cardul introdus.", "Salvat pe card: logs-from-menu /", "Niciun card g\u0103sit. Introduce\u021bi cardul \u0219i ap\u0103sa\u021bi din nou.", "Cardul nu poate fi scris. L\u0103sa\u021bi-l introdus \u0219i reporni\u021bi radioul.",
            "Modificat \u00b7 salva\u021bi", "Valabil doar p\u00e2n\u0103 la oprirea radioului", "Bord", "Set\u0103rile nu au fost aplicate",
            "\u00cenapoi", "Renun\u021b\u0103", "Renun\u021b\u0103 \u0219i ie\u0219i", "Continu\u0103 editarea",
            "Salvarea reconecteaz\u0103 CarPlay pentru o clip\u0103 dac\u0103 o setare o cere.", "Ajutor", "Informa\u021bii", "Ajutor",
            "F\u0103r\u0103 date", "F\u0103r\u0103 ajutor pe aceast\u0103 pagin\u0103", "Oprit", "Pornit",
            "Salveaz\u0103", "Selec\u021bia curent\u0103", "Set\u0103ri", "Modific\u0103ri nesalvate"
        };
    }

    private static String[] ru() {
        return new String[] {
            "\u041c\u0443\u0437\u044b\u043a\u0430", "\u041a\u0430\u0440\u0442\u0430 \u0432 \u043a\u043e\u043c\u0431\u0438\u043d\u0430\u0446\u0438\u0438 \u043f\u0440\u0438\u0431\u043e\u0440\u043e\u0432", "\u0412\u0438\u0434, \u0432\u0440\u0435\u043c\u044f \u043f\u0440\u0438\u0431\u044b\u0442\u0438\u044f, \u043c\u0435\u0441\u0442\u043e \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u0439, \u0444\u0440\u0430\u0433\u043c\u0435\u043d\u0442 \u043a\u0430\u0440\u0442\u044b", "\u0421\u0442\u0440\u0435\u043b\u043a\u0438 \u0438 \u0442\u0435\u043a\u0441\u0442\u044b",
            "\u0421\u0442\u0440\u0435\u043b\u043a\u0438 \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u044b \u0440\u044f\u0434\u043e\u043c \u0441 \u043a\u0430\u0440\u0442\u043e\u0439 \u0438 \u0438\u0445 \u0442\u0435\u043a\u0441\u0442", "\u0422\u0440\u0435\u043a, \u043e\u0431\u043b\u043e\u0436\u043a\u0430, CarPlay \u043d\u0430 \u044d\u043a\u0440\u0430\u043d\u0435 MEDIA", "\u041a\u043d\u043e\u043f\u043a\u0438 \u043d\u0430 \u0440\u0443\u043b\u0435", "\u0421\u043c\u0435\u043d\u0430 \u0432\u0438\u0434\u0430 \u043a\u0430\u0440\u0442\u044b, \u043c\u0430\u0441\u0448\u0442\u0430\u0431",
            "\u0418\u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u0438\u0435 \u0438 \u0441\u043a\u043e\u0440\u043e\u0441\u0442\u044c", "\u041f\u0443\u0442\u044c \u0438\u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u0438\u044f, \u043a\u0430\u0434\u0440\u043e\u0432 \u0432 \u0441\u0435\u043a\u0443\u043d\u0434\u0443", "\u0418\u043d\u0444\u043e\u0440\u043c\u0430\u0446\u0438\u044f", "\u0421\u043e\u0441\u0442\u043e\u044f\u043d\u0438\u0435 \u0438 \u0432\u0435\u0440\u0441\u0438\u044f, \u043d\u0430\u0441\u0442\u0440\u0430\u0438\u0432\u0430\u0442\u044c \u043d\u0435\u0447\u0435\u0433\u043e",
            "\u0412\u044b\u043a\u043b.: \u043a\u0430\u0440\u0442\u044b \u043d\u0435\u0442, \u0441\u0442\u0440\u0435\u043b\u043a\u0438 \u0438 \u0442\u0435\u043a\u0441\u0442\u044b \u043e\u0441\u0442\u0430\u044e\u0442\u0441\u044f. \u0417\u0430\u0442\u0435\u043c \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u0430 \u0441\u043d\u043e\u0432\u0430 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0438\u0442 CarPlay.", "\u0412\u0438\u0434 \u043a\u0430\u0440\u0442\u044b", "\u0422\u0430\u043a\u0436\u0435 \u043a\u043d\u043e\u043f\u043a\u043e\u0439 OK \u043d\u0430 \u0440\u0443\u043b\u0435.", "\u0421 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f\u043c\u0438",
            "\u0422\u043e\u043b\u044c\u043a\u043e \u043a\u0430\u0440\u0442\u0430", "\u0426\u0432\u0435\u0442\u0430 \u043a\u0430\u0440\u0442\u044b", "\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u0435\u0441\u043a\u0438: \u043a\u0430\u043a \u0430\u0432\u0442\u043e\u043c\u043e\u0431\u0438\u043b\u044c (\u0434\u043d\u0435\u0432\u043d\u043e\u0439/\u043d\u043e\u0447\u043d\u043e\u0439 \u0440\u0435\u0436\u0438\u043c, \u0442\u0430\u043a\u0436\u0435 \u0432 \u0442\u0443\u043d\u043d\u0435\u043b\u0435), \u043a\u0430\u043a \u0448\u0442\u0430\u0442\u043d\u0430\u044f \u043a\u0430\u0440\u0442\u0430.", "\u0412\u0441\u0435\u0433\u0434\u0430 \u0441\u0432\u0435\u0442\u043b\u0430\u044f",
            "\u0412\u0441\u0435\u0433\u0434\u0430 \u0442\u0451\u043c\u043d\u0430\u044f", "\u0410\u0432\u0442\u043e\u043c\u043e\u0431\u0438\u043b\u044c \u043d\u0430\u043f\u0440\u044f\u043c\u0443\u044e (DSI)", "\u0422\u0435\u0441\u0442 \u0446\u0432\u0435\u0442\u043e\u0432", "\u0412\u0440\u0435\u043c\u044f \u043f\u0440\u0438\u0431\u044b\u0442\u0438\u044f",
            "\u0422\u043e\u043b\u044c\u043a\u043e \u0432 \u0432\u0438\u0434\u0435 \u0441 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f\u043c\u0438.", "\u0417\u043d\u0430\u043a \u043e\u0433\u0440\u0430\u043d\u0438\u0447\u0435\u043d\u0438\u044f \u0441\u043a\u043e\u0440\u043e\u0441\u0442\u0438", "\u0420\u0438\u0441\u0443\u0435\u0442 \u0442\u0435\u043b\u0435\u0444\u043e\u043d, \u0435\u0441\u043b\u0438 \u044d\u0442\u043e \u0443\u043c\u0435\u0435\u0442 \u0435\u0433\u043e \u043f\u0440\u0438\u043b\u043e\u0436\u0435\u043d\u0438\u0435 \u043a\u0430\u0440\u0442. \u0414\u043b\u044f \u0430\u0432\u0442\u043e\u043c\u043e\u0431\u0438\u043b\u0435\u0439 \u0431\u0435\u0437 \u0440\u0430\u0441\u043f\u043e\u0437\u043d\u0430\u0432\u0430\u043d\u0438\u044f \u0437\u043d\u0430\u043a\u043e\u0432.", "\u041c\u0435\u0441\u0442\u043e \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u0439",
            "\u0422\u043e\u043b\u044c\u043a\u043e \u0432 \u0432\u0438\u0434\u0435 \u0441 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f\u043c\u0438. Waze \u0432\u0441\u0435\u0433\u0434\u0430 \u043f\u043e\u043a\u0430\u0437\u044b\u0432\u0430\u0435\u0442 \u0438\u0445 \u0441\u0432\u0435\u0440\u0445\u0443.", "\u041f\u043e\u0441\u043b\u0435 \u0441\u043e\u0445\u0440\u0430\u043d\u0435\u043d\u0438\u044f \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u0430 \u0441\u043d\u043e\u0432\u0430 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0438\u0442 CarPlay.", "\u0421\u0442\u0440\u0435\u043b\u043a\u0438 \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u044b", "\u0421\u0442\u0440\u0435\u043b\u043a\u0430 \u043f\u043e\u0432\u043e\u0440\u043e\u0442\u0430 \u0438 \u0440\u0430\u0441\u0441\u0442\u043e\u044f\u043d\u0438\u0435, \u0442\u0430\u043a\u0436\u0435 \u0431\u0435\u0437 \u043a\u0430\u0440\u0442\u044b \u043d\u0430 \u043f\u0440\u0438\u0431\u043e\u0440\u0430\u0445.",
            "\u0422\u0435\u043a\u0441\u0442 \u0443 \u0441\u0442\u0440\u0435\u043b\u043a\u0438", "\u0427\u0442\u043e \u043f\u043e\u043a\u0430\u0437\u044b\u0432\u0430\u0435\u0442 \u0441\u0442\u0440\u043e\u043a\u0430 \u0440\u044f\u0434\u043e\u043c \u0441\u043e \u0441\u0442\u0440\u0435\u043b\u043a\u043e\u0439.", "\u0423\u043a\u0430\u0437\u0430\u043d\u0438\u0435", "\u0421\u043b\u0435\u0434\u0443\u044e\u0449\u0430\u044f \u0443\u043b\u0438\u0446\u0430",
            "\u0422\u0435\u043a\u0443\u0449\u0430\u044f \u0443\u043b\u0438\u0446\u0430", "\u0414\u043b\u0438\u043d\u043d\u044b\u0435 \u0442\u0435\u043a\u0441\u0442\u044b", "\u041f\u043e \u043e\u0447\u0435\u0440\u0435\u0434\u0438: \u0442\u0435\u043a\u0441\u0442 \u043f\u043e \u0447\u0430\u0441\u0442\u044f\u043c, \u043a\u0430\u0436\u0434\u0430\u044f \u043f\u043e 3 \u0441\u0435\u043a\u0443\u043d\u0434\u044b.", "CarPlay \u043d\u0430 \u044d\u043a\u0440\u0430\u043d\u0435 MEDIA",
            "MEDIA \u0438 USB \u0431\u0435\u0437 \u0444\u043b\u0435\u0448\u043a\u0438 \u043f\u043e\u043a\u0430\u0437\u044b\u0432\u0430\u044e\u0442 \u0442\u0440\u0435\u043a \u0441 iPhone \u0438 \u0443\u043f\u0440\u0430\u0432\u043b\u044f\u044e\u0442 \u0438\u043c.", "\u0421\u043c\u0435\u043d\u0430 \u0432\u0438\u0434\u0430 \u043a\u043d\u043e\u043f\u043a\u043e\u0439 OK", "\u041f\u0435\u0440\u0435\u043a\u043b\u044e\u0447\u0430\u0435\u0442 \u043c\u0435\u0436\u0434\u0443 \u043a\u0430\u0440\u0442\u043e\u0439 \u0441 \u0443\u043a\u0430\u0437\u0430\u043d\u0438\u044f\u043c\u0438 \u0438 \u0442\u043e\u043b\u044c\u043a\u043e \u043a\u0430\u0440\u0442\u043e\u0439.", "\u0423\u0434\u0435\u0440\u0436\u0438\u0432\u0430\u0442\u044c",
            "\u041d\u0430\u0436\u0430\u0442\u044c \u0434\u0432\u0430\u0436\u0434\u044b", "\u041c\u0430\u0441\u0448\u0442\u0430\u0431 \u043a\u0430\u0440\u0442\u044b \u0441 \u0440\u0443\u043b\u044f", "\u041c\u0430\u0441\u0448\u0442\u0430\u0431 \u0441 \u0440\u0443\u043b\u044f \u043c\u0430\u0441\u0448\u0442\u0430\u0431\u0438\u0440\u0443\u0435\u0442 \u043a\u0430\u0440\u0442\u0443 iPhone. \u0420\u0430\u0431\u043e\u0442\u0430\u0435\u0442 \u0441 Apple \u041a\u0430\u0440\u0442\u0430\u043c\u0438 \u0438 Google \u041a\u0430\u0440\u0442\u0430\u043c\u0438, \u043d\u0435 \u0441 Waze.", "\u0418\u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u0438\u0435 \u043d\u0430\u043f\u0440\u044f\u043c\u0443\u044e, \u0431\u0435\u0437 \u043f\u0440\u0435\u043e\u0431\u0440\u0430\u0437\u043e\u0432\u0430\u043d\u0438\u044f",
            "\u041d\u0430\u0438\u043c\u0435\u043d\u044c\u0448\u0430\u044f \u043d\u0430\u0433\u0440\u0443\u0437\u043a\u0430 \u043d\u0430 \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u0443. \u0412\u043e\u0437\u0432\u0440\u0430\u0449\u0430\u0435\u0442\u0441\u044f \u0441\u0430\u043c\u0430, \u0435\u0441\u043b\u0438 \u0438\u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u0438\u0435 \u0441\u043b\u0438\u0448\u043a\u043e\u043c \u0447\u0430\u0441\u0442\u043e \u043e\u0431\u0440\u044b\u0432\u0430\u0435\u0442\u0441\u044f.", "\u041a\u0430\u0434\u0440\u043e\u0432 \u0432 \u0441\u0435\u043a\u0443\u043d\u0434\u0443", "\u041c\u0435\u043d\u044c\u0448\u0435 \u043a\u0430\u0434\u0440\u043e\u0432 \u0440\u0430\u0437\u0433\u0440\u0443\u0436\u0430\u0435\u0442 \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u0443. \u0417\u0430\u0442\u0435\u043c \u043e\u043d\u0430 \u0441\u043d\u043e\u0432\u0430 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0438\u0442 CarPlay.", "\u042d\u043a\u0440\u0430\u043d \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u044b: \u043c\u0430\u0441\u0448\u0442\u0430\u0431 (%, iOS 26+)",
            "\u0422\u043e\u043b\u044c\u043a\u043e \u0441 iOS 26: \u043d\u0430 \u044d\u043a\u0440\u0430\u043d\u0435 \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u044b \u043f\u043e\u043c\u0435\u0449\u0430\u0435\u0442\u0441\u044f \u0431\u043e\u043b\u044c\u0448\u0435. \u041f\u043e\u0441\u043b\u0435 \u044d\u0442\u043e\u0433\u043e CarPlay \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0430\u0435\u0442\u0441\u044f \u0437\u0430\u043d\u043e\u0432\u043e.", "\u041f\u0440\u0435\u0434\u043b\u0430\u0433\u0430\u0442\u044c CarPlay \u043f\u0440\u0438\u0431\u043e\u0440\u0430\u043c", "\u0424\u0440\u0430\u0433\u043c\u0435\u043d\u0442 \u043a\u0430\u0440\u0442\u044b", "\u041e\u0431\u044b\u0447\u043d\u044b\u0439",
            "\u0410\u0432\u0442\u043e\u043c\u043e\u0431\u0438\u043b\u044c \u043f\u043e \u0446\u0435\u043d\u0442\u0440\u0443", "\u0411\u043e\u043b\u044c\u0448\u0435 \u043a\u0430\u0440\u0442\u044b", "\u041f\u043e \u0446\u0435\u043d\u0442\u0440\u0443, \u0431\u043e\u043b\u044c\u0448\u0435", "\u0411\u043e\u043b\u044c\u0448\u0435 \u043a\u0430\u0440\u0442\u044b +",
            "\u041f\u043e \u0446\u0435\u043d\u0442\u0440\u0443, \u0431\u043e\u043b\u044c\u0448\u0435 +", "\u0412\u0435\u0440\u0445\u043d\u0438\u0439 \u043a\u0440\u0430\u0439 \u043a\u0430\u0440\u0442\u044b", "iPhone \u0440\u0430\u0437\u043c\u0435\u0449\u0430\u0435\u0442 \u0437\u043d\u0430\u043a \u0438 \u0434\u0430\u043d\u043d\u044b\u0435 \u043d\u0438\u0436\u0435 \u044d\u0442\u043e\u0439 \u0441\u0442\u0440\u043e\u043a\u0438. \u041f\u043e\u0441\u043b\u0435 \u044d\u0442\u043e\u0433\u043e CarPlay \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0430\u0435\u0442\u0441\u044f \u0437\u0430\u043d\u043e\u0432\u043e.", "\u041d\u0438\u0436\u043d\u0438\u0439 \u043a\u0440\u0430\u0439 \u043a\u0430\u0440\u0442\u044b",
            "iPhone \u043e\u0441\u0442\u0430\u0432\u043b\u044f\u0435\u0442 \u0441\u0442\u043e\u043b\u044c\u043a\u043e \u0441\u0442\u0440\u043e\u043a \u0441\u0432\u043e\u0431\u043e\u0434\u043d\u044b\u043c\u0438 \u0432\u043d\u0438\u0437\u0443. \u041f\u043e\u0441\u043b\u0435 \u044d\u0442\u043e\u0433\u043e CarPlay \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0430\u0435\u0442\u0441\u044f \u0437\u0430\u043d\u043e\u0432\u043e.", "\u041e\u0431\u044b\u0447\u043d\u044b\u0439", "\u041d\u0430\u043e\u0431\u043e\u0440\u043e\u0442", "\u0412\u044b\u043a\u043b.",
            "\u041f\u043e \u043e\u0447\u0435\u0440\u0435\u0434\u0438", "\u041e\u0434\u043d\u0430 \u0441\u0442\u0440\u043e\u043a\u0430", "\u041d\u0430\u0437\u0432\u0430\u043d\u0438\u0435 \u0438 \u0438\u0441\u043f\u043e\u043b\u043d\u0438\u0442\u0435\u043b\u044c \u043d\u0430 \u043f\u0440\u0438\u0431\u043e\u0440\u0430\u0445", "\u0412\u043c\u0435\u0441\u0442\u043e \u0442\u0435\u043a\u0441\u0442\u0430 Apple CarPlay.",
            "\u041e\u0431\u043b\u043e\u0436\u043a\u0430 \u043d\u0430 \u043f\u0440\u0438\u0431\u043e\u0440\u0430\u0445", "\u0421\u043e\u043e\u0431\u0449\u0430\u0435\u0442 \u043f\u0440\u0438\u0431\u043e\u0440\u0430\u043c \u0438\u0441\u0442\u043e\u0447\u043d\u0438\u043a \u043a\u0430\u043a USB. \u041d\u0443\u0436\u043d\u044b \u043d\u0430\u0437\u0432\u0430\u043d\u0438\u0435 \u0438 \u0438\u0441\u043f\u043e\u043b\u043d\u0438\u0442\u0435\u043b\u044c.", "\u042f\u0437\u044b\u043a / Language", "\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u0435\u0441\u043a\u0438: \u044f\u0437\u044b\u043a \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u044b.",
            "\u0421\u0431\u0440\u043e\u0441\u0438\u0442\u044c \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438", "\u0412\u043e\u0437\u0432\u0440\u0430\u0449\u0430\u0435\u0442 \u0432\u0441\u0435 \u0441\u0442\u0440\u043e\u043a\u0438 \u043a \u0437\u043d\u0430\u0447\u0435\u043d\u0438\u044f\u043c \u043f\u0430\u043a\u0435\u0442\u0430. \u0417\u0430\u0442\u0435\u043c \u043d\u0430\u0436\u043c\u0438\u0442\u0435 \u0421\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u044c.", "\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u0435\u0441\u043a\u0438", "\u0421\u0432\u0435\u0440\u0445\u0443",
            "\u0421\u043b\u0435\u0432\u0430", "\u0421\u043f\u0440\u0430\u0432\u0430", "\u041f\u043e \u0446\u0435\u043d\u0442\u0440\u0443", "\u041f\u043e\u043b\u043e\u0436\u0435\u043d\u0438\u0435 \u0443\u043a\u0430\u0437\u0430\u0442\u0435\u043b\u0435\u0439",
            "\u0413\u0434\u0435 iPhone \u0440\u0430\u0437\u043c\u0435\u0449\u0430\u0435\u0442 \u043a\u0430\u0440\u0442\u043e\u0447\u043a\u0443 \u043f\u043e\u0432\u043e\u0440\u043e\u0442\u0430, \u0432\u0440\u0435\u043c\u044f \u043f\u0440\u0438\u0431\u044b\u0442\u0438\u044f \u0438 \u0437\u043d\u0430\u043a. \u041f\u043e\u0441\u043b\u0435 \u044d\u0442\u043e\u0433\u043e CarPlay \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0430\u0435\u0442\u0441\u044f \u0437\u0430\u043d\u043e\u0432\u043e.", "\u041c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u0430 \u0438 \u043f\u0430\u043a\u0435\u0442", "\u0412\u0435\u0440\u0441\u0438\u044f HMI", "Skin",
            "\u0417\u0430\u0449\u0438\u0442\u043d\u044b\u0439 \u0432\u044b\u043a\u043b\u044e\u0447\u0430\u0442\u0435\u043b\u044c", "\u0421\u0440\u0430\u0431\u043e\u0442\u0430\u043b - \u0432\u0441\u0451 \u043e\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d\u043e", "\u041d\u0435 \u0441\u0440\u0430\u0431\u043e\u0442\u0430\u043b", "\u0414\u0430\u043d\u043d\u044b\u0435 \u0441\u0442\u0440\u0435\u043b\u043e\u043a \u043f\u0435\u0440\u0435\u0434\u0430\u043d\u044b",
            "\u0422\u0440\u0435\u043a \u0441 iPhone", "\u041e\u0431\u043b\u043e\u0436\u043a\u0430", "\u041f\u0440\u0435\u0434\u043b\u043e\u0436\u0435\u043d\u0430 \u043f\u0440\u0438\u0431\u043e\u0440\u0430\u043c", "\u0424\u0430\u0439\u043b \u0438\u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u0438\u044f \u0435\u0441\u0442\u044c, \u043d\u0435 \u043f\u0440\u0435\u0434\u043b\u043e\u0436\u0435\u043d",
            "\u041d\u0435\u0442 \u0444\u0430\u0439\u043b\u0430 \u0438\u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u0438\u044f", "\u041e\u0448\u0438\u0431\u043a\u0438 \u043c\u0435\u043d\u044e", "\u041e\u0431\u043d\u043e\u0432\u0438\u0442\u044c", "\u0421\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u044c \u0436\u0443\u0440\u043d\u0430\u043b\u044b \u043d\u0430 \u043a\u0430\u0440\u0442\u0443",
            "\u0421\u043e\u0445\u0440\u0430\u043d\u0435\u043d\u0438\u0435 \u0436\u0443\u0440\u043d\u0430\u043b\u043e\u0432, \u043d\u0435 \u0432\u044b\u043d\u0438\u043c\u0430\u0439\u0442\u0435 \u043a\u0430\u0440\u0442\u0443.", "\u0421\u043e\u0445\u0440\u0430\u043d\u0435\u043d\u043e \u043d\u0430 \u043a\u0430\u0440\u0442\u0435: logs-from-menu /", "\u041a\u0430\u0440\u0442\u0430 \u043d\u0435 \u043d\u0430\u0439\u0434\u0435\u043d\u0430. \u0412\u0441\u0442\u0430\u0432\u044c\u0442\u0435 \u043a\u0430\u0440\u0442\u0443 \u0438 \u043d\u0430\u0436\u043c\u0438\u0442\u0435 \u0435\u0449\u0451 \u0440\u0430\u0437.", "\u041d\u0430 \u043a\u0430\u0440\u0442\u0443 \u043d\u0435\u043b\u044c\u0437\u044f \u0437\u0430\u043f\u0438\u0441\u0430\u0442\u044c. \u041e\u0441\u0442\u0430\u0432\u044c\u0442\u0435 \u0435\u0451 \u0438 \u043f\u0435\u0440\u0435\u0437\u0430\u043f\u0443\u0441\u0442\u0438\u0442\u0435 \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u0443.",
            "\u0418\u0437\u043c\u0435\u043d\u0435\u043d\u043e \u00b7 \u0441\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u0435", "\u0414\u0435\u0439\u0441\u0442\u0432\u0443\u0435\u0442 \u0442\u043e\u043b\u044c\u043a\u043e \u0434\u043e \u0432\u044b\u043a\u043b\u044e\u0447\u0435\u043d\u0438\u044f \u043c\u0430\u0433\u043d\u0438\u0442\u043e\u043b\u044b", "\u041f\u0440\u0438\u0431\u043e\u0440\u044b", "\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u043d\u0435 \u043f\u0440\u0438\u043c\u0435\u043d\u0435\u043d\u044b",
            "\u041d\u0430\u0437\u0430\u0434", "\u041e\u0442\u043c\u0435\u043d\u0438\u0442\u044c", "\u041e\u0442\u043c\u0435\u043d\u0438\u0442\u044c \u0438 \u0432\u044b\u0439\u0442\u0438", "\u041f\u0440\u043e\u0434\u043e\u043b\u0436\u0438\u0442\u044c \u043f\u0440\u0430\u0432\u043a\u0443",
            "\u0421\u043e\u0445\u0440\u0430\u043d\u0435\u043d\u0438\u0435 \u043d\u0430 \u043c\u0433\u043d\u043e\u0432\u0435\u043d\u0438\u0435 \u043f\u0435\u0440\u0435\u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0430\u0435\u0442 CarPlay, \u0435\u0441\u043b\u0438 \u044d\u0442\u043e\u0433\u043e \u0442\u0440\u0435\u0431\u0443\u0435\u0442 \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0430.", "\u0421\u043f\u0440\u0430\u0432\u043a\u0430", "\u0418\u043d\u0444\u043e\u0440\u043c\u0430\u0446\u0438\u044f", "\u0421\u043f\u0440\u0430\u0432\u043a\u0430",
            "\u041d\u0435\u0442 \u0434\u0430\u043d\u043d\u044b\u0445", "\u041d\u0430 \u044d\u0442\u043e\u0439 \u0441\u0442\u0440\u0430\u043d\u0438\u0446\u0435 \u043d\u0435\u0442 \u0441\u043f\u0440\u0430\u0432\u043a\u0438", "\u0412\u044b\u043a\u043b.", "\u0412\u043a\u043b.",
            "\u0421\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u044c", "\u0422\u0435\u043a\u0443\u0449\u0438\u0439 \u0432\u044b\u0431\u043e\u0440", "\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438", "\u041d\u0435\u0441\u043e\u0445\u0440\u0430\u043d\u0451\u043d\u043d\u044b\u0435 \u0438\u0437\u043c\u0435\u043d\u0435\u043d\u0438\u044f"
        };
    }

    private static String[] sk() {
        return new String[] {
            "Hudba", "Mapa v pr\u00edstrojovom \u0161t\u00edte", "Zobrazenie, \u010das pr\u00edchodu, umiestnenie pokynov, v\u00fdrez mapy", "\u0160\u00edpky a texty",
            "\u0160\u00edpky r\u00e1dia ved\u013ea mapy a ich text", "Skladba, obal, CarPlay na obrazovke MEDIA", "Tla\u010didl\u00e1 na volante", "Zmena zobrazenia mapy, zoom",
            "Obraz a r\u00fdchlos\u0165", "Cesta obrazu, sn\u00edmky za sekundu", "Inform\u00e1cie", "Stav a verzia, ni\u010d na nastavenie",
            "Vypnut\u00e9: \u017eiadna mapa, \u0161\u00edpky a texty zost\u00e1vaj\u00fa. R\u00e1dio potom CarPlay znova pripoj\u00ed.", "Zobrazenie mapy", "Aj tla\u010didlom OK na volante.", "S pokynmi",
            "Len mapa", "Farby mapy", "Automaticky: ako vozidlo (denn\u00fd/no\u010dn\u00fd re\u017eim, aj v tuneli), ako tov\u00e1rensk\u00e1 mapa.", "V\u017edy svetl\u00e9",
            "V\u017edy tmav\u00e9", "Auto priamo (DSI)", "Test farieb", "\u010cas pr\u00edchodu",
            "Len v zobrazen\u00ed s pokynmi.", "Zna\u010dka r\u00fdchlostn\u00e9ho limitu", "Kresl\u00ed ju telef\u00f3n, ak to jeho mapy vedia. Pre vozidl\u00e1 bez rozpozn\u00e1vania zna\u010diek.", "Umiestnenie pokynov",
            "Len v zobrazen\u00ed s pokynmi. Waze ich v\u017edy ukazuje hore.", "R\u00e1dio po ulo\u017een\u00ed CarPlay znova pripoj\u00ed.", "\u0160\u00edpky r\u00e1dia", "\u0160\u00edpka odbo\u010denia a vzdialenos\u0165, aj bez mapy v \u0161t\u00edte.",
            "Text pri \u0161\u00edpke", "\u010co hovor\u00ed riadok ved\u013ea \u0161\u00edpky.", "Pokyn", "\u010eal\u0161ia ulica",
            "Aktu\u00e1lna ulica", "Dlh\u00e9 texty", "Striedavo: text po \u010dastiach, ka\u017ed\u00e1 3 sekundy.", "CarPlay na obrazovke MEDIA",
            "MEDIA a USB bez k\u013e\u00fa\u010da ukazuj\u00fa skladbu z iPhonu a ovl\u00e1daj\u00fa ju.", "Zmena zobrazenia tla\u010didlom OK", "Prep\u00edna medzi mapou s pokynmi a samotnou mapou.", "Podr\u017ea\u0165",
            "Stla\u010di\u0165 dvakr\u00e1t", "Zoom mapy z volantu", "Zoom z volantu pribli\u017euje mapu iPhonu. Funguje s Apple Mapami a Google Maps, nie s Waze.", "Obraz priamo, bez prevodu",
            "Najmen\u0161ia z\u00e1\u0165a\u017e r\u00e1dia. Vr\u00e1ti sa samo, ke\u010f sa obraz pr\u00edli\u0161 \u010dasto preru\u0161\u00ed.", "Sn\u00edmky za sekundu", "Menej sn\u00edmok r\u00e1diu u\u013eav\u00ed. Potom CarPlay znova pripoj\u00ed.", "Obrazovka r\u00e1dia: mierka (%, iOS 26+)",
            "Len od iOS 26: na obrazovku r\u00e1dia sa zmest\u00ed viac. Potom sa CarPlay znova pripoj\u00ed.", "Pon\u00faknu\u0165 CarPlay \u0161t\u00edtu", "V\u00fdrez mapy", "Norm\u00e1lne",
            "Vozidlo v strede", "Viac mapy", "V strede, viac", "Viac mapy +",
            "V strede, viac +", "Horn\u00fd okraj mapy", "iPhone umiestni zna\u010dku a \u00fadaje pod tento riadok. CarPlay sa potom znova pripoj\u00ed.", "Doln\u00fd okraj mapy",
            "iPhone ponech\u00e1 dole to\u013eko riadkov vo\u013en\u00fdch. CarPlay sa potom znova pripoj\u00ed.", "Norm\u00e1lne", "Obr\u00e1tene", "Vypnut\u00e9",
            "Striedavo", "Jeden riadok", "N\u00e1zov a interpret v \u0161t\u00edte", "Namiesto textu Apple CarPlay.",
            "Obal v \u0161t\u00edte", "Hl\u00e1si \u0161t\u00edtu zdroj ako USB. Potrebuje n\u00e1zov a interpreta.", "Jazyk / Language", "Automaticky: jazyk r\u00e1dia.",
            "Obnovi\u0165 nastavenia", "Vr\u00e1ti v\u0161etky riadky na hodnoty bal\u00edka. Potom stla\u010dte Ulo\u017ei\u0165.", "Automaticky", "Hore",
            "V\u013eavo", "Vpravo", "V strede", "Poloha \u00fadajov",
            "Kam iPhone umiestni kartu odbo\u010denia, \u010das pr\u00edchodu a zna\u010dku. Potom sa CarPlay znova pripoj\u00ed.", "R\u00e1dio a bal\u00edk", "Verzia HMI", "Skin",
            "Ochrann\u00fd sp\u00edna\u010d", "Vypol - v\u0161etko je v pokoji", "Nevypol", "D\u00e1ta \u0161\u00edpok odovzdan\u00e9",
            "Skladba z iPhonu", "Obal", "Pon\u00faknut\u00fd \u0161t\u00edtu", "S\u00fabor obr\u00e1zka je, nepon\u00faknut\u00fd",
            "\u017diadny s\u00fabor obr\u00e1zka", "Chyby menu", "Obnovi\u0165", "Ulo\u017ei\u0165 protokoly na kartu",
            "Ukladanie protokolov, nechajte kartu zasunut\u00fa.", "Ulo\u017een\u00e9 na karte: logs-from-menu /", "Karta sa nena\u0161la. Vlo\u017ete kartu a stla\u010dte znova.", "Na kartu sa ned\u00e1 zapisova\u0165. Nechajte ju zasunut\u00fa a re\u0161tartujte r\u00e1dio.",
            "Zmenen\u00e9 \u00b7 ulo\u017ete, pros\u00edm", "Plat\u00ed len do vypnutia r\u00e1dia", "\u0160t\u00edt", "Nastavenia neboli pou\u017eit\u00e9",
            "Sp\u00e4\u0165", "Zahodi\u0165", "Zahodi\u0165 a ukon\u010di\u0165", "Pokra\u010dova\u0165 v \u00faprav\u00e1ch",
            "Ulo\u017eenie na chv\u00ed\u013eu znova pripoj\u00ed CarPlay, ak to nastavenie vy\u017eaduje.", "Pomocn\u00edk", "Inform\u00e1cie", "Pomocn\u00edk",
            "\u017diadne d\u00e1ta", "Na tejto str\u00e1nke nie je pomocn\u00edk", "Vypnut\u00e9", "Zapnut\u00e9",
            "Ulo\u017ei\u0165", "Aktu\u00e1lny v\u00fdber", "Nastavenia", "Neulo\u017een\u00e9 zmeny"
        };
    }

    private static String[] sl() {
        return new String[] {
            "Glasba", "Zemljevid v instrumentni plo\u0161\u010di", "Pogled, \u010das prihoda, mesto navodil, izrez zemljevida", "Pu\u0161\u010dice in besedila",
            "Pu\u0161\u010dice radia ob zemljevidu in njihovo besedilo", "Skladba, ovitek, CarPlay na zaslonu MEDIA", "Tipke na volanu", "Menjava pogleda zemljevida, pove\u010dava",
            "Slika in hitrost", "Pot slike, slik na sekundo", "Informacije", "Stanje in razli\u010dica, ni\u010d za nastaviti",
            "Izklopljeno: brez zemljevida, pu\u0161\u010dice in besedila ostanejo. Radio nato znova pove\u017ee CarPlay.", "Pogled zemljevida", "Tudi s tipko OK na volanu.", "Z navodili",
            "Samo zemljevid", "Barve zemljevida", "Samodejno: kot vozilo (dnevni/no\u010dni na\u010din, tudi v predoru), kot tovarni\u0161ki zemljevid.", "Vedno svetlo",
            "Vedno temno", "Avto neposredno (DSI)", "Preizkus barv", "\u010cas prihoda",
            "Samo v pogledu z navodili.", "Znak omejitve hitrosti", "Nari\u0161e ga telefon, \u010de njegova aplikacija zemljevidov to zmore. Za vozila brez prepoznave znakov.", "Mesto navodil",
            "Samo v pogledu z navodili. Waze jih vedno prika\u017ee zgoraj.", "Radio po shranjevanju znova pove\u017ee CarPlay.", "Pu\u0161\u010dice radia", "Pu\u0161\u010dica zavoja in razdalja, tudi brez zemljevida v plo\u0161\u010di.",
            "Besedilo ob pu\u0161\u010dici", "Kaj pove vrstica ob pu\u0161\u010dici.", "Navodilo", "Naslednja ulica",
            "Trenutna ulica", "Dolga besedila", "Izmeni\u010dno: besedilo po delih, vsak 3 sekunde.", "CarPlay na zaslonu MEDIA",
            "MEDIA in USB brez klju\u010dka prika\u017eeta skladbo z iPhona in jo upravljata.", "Menjava pogleda s tipko OK", "Preklaplja med zemljevidom z navodili in samim zemljevidom.", "Dr\u017eati",
            "Pritisniti dvakrat", "Pove\u010dava zemljevida z volana", "Pove\u010dava z volana pove\u010da zemljevid iPhona. Deluje z Apple Maps in Google Maps, ne z Waze.", "Slika neposredno, brez pretvorbe",
            "Najmanj\u0161a obremenitev radia. Sam se vrne, \u010de se slika prepogosto prekine.", "Slik na sekundo", "Manj slik razbremeni radio. Nato znova pove\u017ee CarPlay.", "Zaslon radia: merilo (%, iOS 26+)",
            "Samo od iOS 26: na zaslon radia gre ve\u010d. Nato se CarPlay znova pove\u017ee.", "Ponudi CarPlay instrumentni plo\u0161\u010di", "Izrez zemljevida", "Obi\u010dajno",
            "Vozilo na sredini", "Ve\u010d zemljevida", "Na sredini, ve\u010d", "Ve\u010d zemljevida +",
            "Na sredini, ve\u010d +", "Zgornji rob zemljevida", "iPhone postavi znak in podatke pod to vrstico. CarPlay se nato znova pove\u017ee.", "Spodnji rob zemljevida",
            "iPhone spodaj pusti toliko vrstic prostih. CarPlay se nato znova pove\u017ee.", "Obi\u010dajno", "Obrnjeno", "Izklopljeno",
            "Izmeni\u010dno", "Ena vrstica", "Naslov in izvajalec v plo\u0161\u010di", "Namesto besedila Apple CarPlay.",
            "Ovitek v plo\u0161\u010di", "Plo\u0161\u010di javi vir kot USB. Potrebuje naslov in izvajalca.", "Jezik / Language", "Samodejno: jezik radia.",
            "Ponastavi nastavitve", "Vrne vse vrstice na vrednosti paketa. Nato pritisnite Shrani.", "Samodejno", "Zgoraj",
            "Levo", "Desno", "Sredina", "Polo\u017eaj prikazov",
            "Kam iPhone postavi kartico zavoja, \u010das prihoda in znak. Nato se CarPlay znova pove\u017ee.", "Radio in paket", "Razli\u010dica HMI", "Skin",
            "Za\u0161\u010ditno stikalo", "Spro\u017eeno - vse miruje", "Ni spro\u017eeno", "Podatki pu\u0161\u010dic posredovani",
            "Skladba z iPhona", "Ovitek", "Ponujen plo\u0161\u010di", "Slikovna datoteka obstaja, ni ponujena",
            "Ni slikovne datoteke", "Napake menija", "Osve\u017ei", "Shrani dnevnike na kartico",
            "Shranjevanje dnevnikov, pustite kartico vstavljeno.", "Shranjeno na kartici: logs-from-menu /", "Kartice ni mogo\u010de najti. Vstavite kartico in pritisnite znova.", "Na kartico ni mogo\u010de pisati. Pustite jo vstavljeno in znova za\u017eenite radio.",
            "Spremenjeno \u00b7 shranite", "Velja samo do izklopa radia", "Plo\u0161\u010da", "Nastavitve niso bile uporabljene",
            "Nazaj", "Zavrzi", "Zavrzi in zapri", "Nadaljuj urejanje",
            "Shranjevanje za trenutek znova pove\u017ee CarPlay, \u010de nastavitev to zahteva.", "Pomo\u010d", "Informacije", "Pomo\u010d",
            "Ni podatkov", "Na tej strani ni pomo\u010di", "Izklopljeno", "Vklopljeno",
            "Shrani", "Trenutna izbira", "Nastavitve", "Neshranjene spremembe"
        };
    }

    private static String[] sr() {
        return new String[] {
            "Muzika", "Mapa u instrument tabli", "Prikaz, vreme dolaska, mesto uputstava, ise\u010dak mape", "Strelice i tekstovi",
            "Strelice radija pored mape i njihov tekst", "Pesma, omot, CarPlay na ekranu MEDIA", "Tasteri na volanu", "Promena prikaza mape, zum",
            "Slika i brzina", "Put slike, slika u sekundi", "Informacije", "Stanje i verzija, nema \u0161ta da se podesi",
            "Isklju\u010deno: nema mape, strelice i tekstovi ostaju. Radio zatim ponovo povezuje CarPlay.", "Prikaz mape", "Tako\u0111e tasterom OK na volanu.", "Sa uputstvima",
            "Samo mapa", "Boje mape", "Automatski: kao vozilo (dnevni/no\u0107ni re\u017eim, i u tunelu), kao fabri\u010dka mapa.", "Uvek svetlo",
            "Uvek tamno", "Auto direktno (DSI)", "Test boja", "Vreme dolaska",
            "Samo u prikazu sa uputstvima.", "Znak ograni\u010denja brzine", "Crta ga telefon ako njegova aplikacija mapa to mo\u017ee. Za vozila bez prepoznavanja znakova.", "Mesto uputstava",
            "Samo u prikazu sa uputstvima. Waze ih uvek prikazuje gore.", "Radio ponovo povezuje CarPlay posle \u010duvanja.", "Strelice radija", "Strelica skretanja i rastojanje, i bez mape u tabli.",
            "Tekst uz strelicu", "\u0160ta ka\u017ee red pored strelice.", "Uputstvo", "Slede\u0107a ulica",
            "Trenutna ulica", "Dugi tekstovi", "Naizmeni\u010dno: tekst u delovima, svaki 3 sekunde.", "CarPlay na ekranu MEDIA",
            "MEDIA i USB bez memorije prikazuju pesmu sa iPhone-a i upravljaju njome.", "Promena prikaza tasterom OK", "Menja izme\u0111u mape sa uputstvima i same mape.", "Dr\u017eati",
            "Pritisnuti dvaput", "Zum mape sa volana", "Zum sa volana zumira mapu iPhone-a. Radi sa Apple Maps i Google Maps, ne sa Waze.", "Slika direktno, bez pretvaranja",
            "Najmanje optere\u0107enje radija. Sam se vra\u0107a ako se slika pre\u010desto prekida.", "Slika u sekundi", "Manje slika rastere\u0107uje radio. Zatim ponovo povezuje CarPlay.", "Ekran radija: razmera (%, iOS 26+)",
            "Samo od iOS 26: na ekran radija staje vi\u0161e. Posle toga se CarPlay ponovo povezuje.", "Ponudi CarPlay instrument tabli", "Ise\u010dak mape", "Normalno",
            "Vozilo u sredini", "Vi\u0161e mape", "U sredini, vi\u0161e", "Vi\u0161e mape +",
            "U sredini, vi\u0161e +", "Gornja ivica mape", "iPhone postavlja znak i podatke ispod ovog reda. CarPlay se zatim ponovo povezuje.", "Donja ivica mape",
            "iPhone ostavlja toliko redova slobodnih na dnu. CarPlay se zatim ponovo povezuje.", "Normalno", "Obrnuto", "Isklju\u010deno",
            "Naizmeni\u010dno", "Jedan red", "Naslov i izvo\u0111a\u010d u tabli", "Umesto teksta Apple CarPlay.",
            "Omot u tabli", "Javlja tabli izvor kao USB. Treba naslov i izvo\u0111a\u010d.", "Jezik / Language", "Automatski: jezik radija.",
            "Vrati pode\u0161avanja", "Vra\u0107a sve redove na vrednosti paketa. Zatim pritisnite Sa\u010duvaj.", "Automatski", "Gore",
            "Levo", "Desno", "Sredina", "Polo\u017eaj prikaza",
            "Gde iPhone stavlja karticu skretanja, vreme dolaska i znak. Posle toga se CarPlay ponovo povezuje.", "Radio i paket", "Verzija HMI", "Skin",
            "Za\u0161titni prekida\u010d", "Aktiviran - sve miruje", "Nije aktiviran", "Podaci strelica prosle\u0111eni",
            "Pesma sa iPhone-a", "Omot", "Ponu\u0111en tabli", "Datoteka slike postoji, nije ponu\u0111ena",
            "Nema datoteke slike", "Gre\u0161ke menija", "Osve\u017ei", "Sa\u010duvaj zapise na karticu",
            "\u010cuvanje zapisa, ostavite karticu unutra.", "Sa\u010duvano na kartici: logs-from-menu /", "Kartica nije prona\u0111ena. Ubacite karticu i pritisnite ponovo.", "Na karticu se ne mo\u017ee pisati. Ostavite je unutra i ponovo pokrenite radio.",
            "Promenjeno \u00b7 sa\u010duvajte", "Va\u017ei samo dok se radio ne isklju\u010di", "Tabla", "Pode\u0161avanja nisu primenjena",
            "Nazad", "Odbaci", "Odbaci i iza\u0111i", "Nastavi ure\u0111ivanje",
            "\u010cuvanje nakratko ponovo povezuje CarPlay ako pode\u0161avanje to tra\u017ei.", "Pomo\u0107", "Informacije", "Pomo\u0107",
            "Nema podataka", "Nema pomo\u0107i na ovoj stranici", "Isklju\u010deno", "Uklju\u010deno",
            "Sa\u010duvaj", "Trenutni izbor", "Pode\u0161avanja", "Nesa\u010duvane promene"
        };
    }

    private static String[] sv() {
        return new String[] {
            "Musik", "Karta i instrumentpanelen", "Vy, ankomsttid, anvisningarnas plats, kartutsnitt", "Pilar och texter",
            "Radions pilar bredvid kartan och deras text", "Sp\u00e5r, omslag, CarPlay p\u00e5 MEDIA-sk\u00e4rmen", "Rattknappar", "Byt kartvy, zoom",
            "Bild och hastighet", "Bildens v\u00e4g, bilder per sekund", "Information", "Status och version, inget att st\u00e4lla in",
            "Av: ingen karta, pilar och texter finns kvar. Radion ansluter CarPlay igen efter\u00e5t.", "Kartvy", "\u00c4ven med rattens OK-knapp.", "Med anvisningar",
            "Endast karta", "Kartans f\u00e4rger", "Automatiskt: som bilen (dag/natt-l\u00e4ge, \u00e4ven i tunnel), som fabrikskartan.", "Alltid ljus",
            "Alltid m\u00f6rk", "Bil direkt (DSI)", "F\u00e4rgtest", "Ankomsttid",
            "Endast i vyn med anvisningar.", "Hastighetsskylt", "Ritas av telefonen om kartappen kan det. F\u00f6r bilar utan skyltavl\u00e4sning.", "Anvisningarnas plats",
            "Endast i vyn med anvisningar. Waze visar dem alltid \u00f6verst.", "Radion ansluter CarPlay igen efter Spara.", "Radions pilar", "Sv\u00e4ngpil och avst\u00e5nd, \u00e4ven utan kartan i panelen.",
            "Text vid pilen", "Vad raden bredvid pilen visar.", "Anvisning", "N\u00e4sta gata",
            "Aktuell gata", "L\u00e5nga texter", "V\u00e4xelvis: texten i delar, 3 sekunder var.", "CarPlay p\u00e5 MEDIA-sk\u00e4rmen",
            "MEDIA och USB utan minne visar iPhonens sp\u00e5r och styr det.", "Byt vy med OK", "V\u00e4xlar mellan kartan med anvisningar och endast kartan.", "H\u00e5ll in",
            "Tryck tv\u00e5 g\u00e5nger", "Kartzoom fr\u00e5n ratten", "Zoom fr\u00e5n ratten zoomar iPhonens karta. Fungerar med Apple Kartor och Google Maps, inte med Waze.", "Bild direkt, utan omvandling",
            "Minst belastning f\u00f6r radion. G\u00e5r tillbaka sj\u00e4lv om bilden bryts f\u00f6r ofta.", "Bilder per sekund", "F\u00e4rre bilder avlastar radion. Den ansluter CarPlay igen efter\u00e5t.", "Radions sk\u00e4rm: skalning (%, iOS 26+)",
            "Endast fr\u00e5n iOS 26: mer f\u00e5r plats p\u00e5 radions sk\u00e4rm. D\u00e4refter ansluter CarPlay igen.", "Erbjud CarPlay till panelen", "Kartutsnitt", "Normal",
            "Bilen i mitten", "Mer karta", "Mitten, mer", "Mer karta +",
            "Mitten, mer +", "Kartans \u00f6vre kant", "iPhone placerar skylt och uppgifter under den h\u00e4r raden. CarPlay ansluter sedan p\u00e5 nytt.", "Kartans nedre kant",
            "iPhone l\u00e4mnar s\u00e5 m\u00e5nga rader fria nederst. CarPlay ansluter sedan p\u00e5 nytt.", "Normal", "Omv\u00e4nd", "Av",
            "V\u00e4xelvis", "En rad", "Titel och artist i panelen", "I st\u00e4llet f\u00f6r texten Apple CarPlay.",
            "Omslag i panelen", "Anger k\u00e4llan f\u00f6r panelen som USB. Kr\u00e4ver titel och artist.", "Spr\u00e5k / Language", "Automatiskt: radions spr\u00e5k.",
            "\u00c5terst\u00e4ll inst\u00e4llningar", "\u00c5terst\u00e4ller alla rader till paketets v\u00e4rden. Tryck sedan p\u00e5 Spara.", "Automatiskt", "\u00d6verst",
            "V\u00e4nster", "H\u00f6ger", "Mitten", "Visningarnas placering",
            "Var iPhone placerar sv\u00e4ngkortet, ankomsttiden och skylten. D\u00e4refter ansluter CarPlay igen.", "Radio och paket", "HMI-version", "Skin",
            "Skyddsbrytare", "Utl\u00f6st - allt vilar", "Inte utl\u00f6st", "Pildata vidarebefordrade",
            "Sp\u00e5r fr\u00e5n iPhone", "Omslag", "Erbjudet till panelen", "Bildfil finns, inte erbjuden",
            "Ingen bildfil", "Menyfel", "Uppdatera", "Spara loggar p\u00e5 kortet",
            "Sparar loggarna, l\u00e5t kortet sitta kvar.", "Sparat p\u00e5 kortet: logs-from-menu /", "Inget kort hittades. S\u00e4tt i kortet och tryck igen.", "Kortet kan inte skrivas. L\u00e5t det sitta kvar och starta om radion.",
            "\u00c4ndrat \u00b7 spara", "G\u00e4ller bara tills radion st\u00e4ngs av", "Panel", "Inst\u00e4llningarna till\u00e4mpades inte",
            "Tillbaka", "F\u00f6rkasta", "F\u00f6rkasta och avsluta", "Forts\u00e4tt redigera",
            "Spara ansluter CarPlay igen en kort stund om en inst\u00e4llning kr\u00e4ver det.", "Hj\u00e4lp", "Information", "Hj\u00e4lp",
            "Inga data", "Ingen hj\u00e4lp p\u00e5 den h\u00e4r sidan", "Av", "P\u00e5",
            "Spara", "Aktuellt val", "Inst\u00e4llningar", "Osparade \u00e4ndringar"
        };
    }

    private static String[] tr() {
        return new String[] {
            "M\u00fczik", "G\u00f6sterge panelinde harita", "G\u00f6r\u00fcn\u00fcm, var\u0131\u015f saati, talimatlar\u0131n yeri, harita kesiti", "Oklar ve metinler",
            "Radyonun haritan\u0131n yan\u0131ndaki oklar\u0131 ve metinleri", "Par\u00e7a, kapak, MEDIA ekran\u0131nda CarPlay", "Direksiyon tu\u015flar\u0131", "Harita g\u00f6r\u00fcn\u00fcm\u00fcn\u00fc de\u011fi\u015ftir, yak\u0131nla\u015ft\u0131rma",
            "G\u00f6r\u00fcnt\u00fc ve h\u0131z", "G\u00f6r\u00fcnt\u00fcn\u00fcn yolu, saniyedeki g\u00f6r\u00fcnt\u00fc say\u0131s\u0131", "Bilgi", "Durum ve s\u00fcr\u00fcm, ayarlanacak bir \u015fey yok",
            "Kapal\u0131: harita yok, oklar ve metinler kal\u0131r. Radyo sonra CarPlay'i yeniden ba\u011flar.", "Harita g\u00f6r\u00fcn\u00fcm\u00fc", "Direksiyondaki OK tu\u015fuyla da.", "Talimatlarla",
            "Yaln\u0131zca harita", "Harita renkleri", "Otomatik: ara\u00e7 gibi (g\u00fcnd\u00fcz/gece tasar\u0131m\u0131, t\u00fcnelde de), fabrika haritas\u0131 gibi.", "Her zaman a\u00e7\u0131k",
            "Her zaman koyu", "Ara\u00e7 do\u011frudan (DSI)", "Renk testi", "Var\u0131\u015f saati",
            "Yaln\u0131zca talimatl\u0131 g\u00f6r\u00fcn\u00fcmde.", "H\u0131z s\u0131n\u0131r\u0131 levhas\u0131", "Harita uygulamas\u0131 yapabiliyorsa telefon \u00e7izer. Levha tan\u0131mas\u0131 olmayan ara\u00e7lar i\u00e7in.", "Talimatlar\u0131n yeri",
            "Yaln\u0131zca talimatl\u0131 g\u00f6r\u00fcn\u00fcmde. Waze onlar\u0131 her zaman \u00fcstte g\u00f6sterir.", "Radyo kaydettikten sonra CarPlay'i yeniden ba\u011flar.", "Radyonun oklar\u0131", "D\u00f6n\u00fc\u015f oku ve mesafe, panelde harita olmadan da.",
            "Okun metni", "Okun yan\u0131ndaki sat\u0131r\u0131n ne g\u00f6sterdi\u011fi.", "Talimat", "Sonraki sokak",
            "Ge\u00e7erli sokak", "Uzun metinler", "S\u0131rayla: metin par\u00e7alar h\u00e2linde, her biri 3 saniye.", "MEDIA ekran\u0131nda CarPlay",
            "Bellek tak\u0131l\u0131 de\u011filken MEDIA ve USB, iPhone'daki par\u00e7ay\u0131 g\u00f6sterir ve kontrol eder.", "G\u00f6r\u00fcn\u00fcm\u00fc OK ile de\u011fi\u015ftir", "Talimatl\u0131 harita ile yaln\u0131zca harita aras\u0131nda ge\u00e7i\u015f yapar.", "Bas\u0131l\u0131 tut",
            "\u0130ki kez bas", "Direksiyondan harita yak\u0131nla\u015ft\u0131rma", "Direksiyondaki yak\u0131nla\u015ft\u0131rma iPhone'un haritas\u0131n\u0131 yak\u0131nla\u015ft\u0131r\u0131r. Apple Haritalar ve Google Haritalar ile \u00e7al\u0131\u015f\u0131r, Waze ile \u00e7al\u0131\u015fmaz.", "G\u00f6r\u00fcnt\u00fc do\u011frudan, d\u00f6n\u00fc\u015ft\u00fcrmeden",
            "Radyo i\u00e7in en az y\u00fck. G\u00f6r\u00fcnt\u00fc \u00e7ok s\u0131k kesilirse kendili\u011finden geri d\u00f6ner.", "Saniyedeki g\u00f6r\u00fcnt\u00fc say\u0131s\u0131", "Daha az g\u00f6r\u00fcnt\u00fc radyoyu rahatlat\u0131r. Sonra CarPlay'i yeniden ba\u011flar.", "Radyo ekran\u0131: \u00f6l\u00e7ek (%, iOS 26+)",
            "Yaln\u0131zca iOS 26 ve sonras\u0131: radyo ekran\u0131na daha fazlas\u0131 s\u0131\u011far. Ard\u0131ndan CarPlay yeniden ba\u011flan\u0131r.", "CarPlay'i g\u00f6sterge paneline sun", "Harita kesiti", "Normal",
            "Ara\u00e7 ortada", "Daha fazla harita", "Ortada, daha fazla", "Daha fazla harita +",
            "Ortada, daha fazla +", "Haritan\u0131n \u00fcst kenar\u0131", "iPhone levhay\u0131 ve bilgileri bu sat\u0131r\u0131n alt\u0131na yerle\u015ftirir. CarPlay ard\u0131ndan yeniden ba\u011flan\u0131r.", "Haritan\u0131n alt kenar\u0131",
            "iPhone altta bu kadar sat\u0131r\u0131 bo\u015f b\u0131rak\u0131r. CarPlay ard\u0131ndan yeniden ba\u011flan\u0131r.", "Normal", "Ters", "Kapal\u0131",
            "S\u0131rayla", "Tek sat\u0131r", "Panelde ba\u015fl\u0131k ve sanat\u00e7\u0131", "Apple CarPlay metninin yerine.",
            "Panelde kapak resmi", "Kayna\u011f\u0131 panele USB olarak bildirir. Ba\u015fl\u0131k ve sanat\u00e7\u0131 gerekir.", "Dil / Language", "Otomatik: radyonun dili.",
            "Ayarlar\u0131 s\u0131f\u0131rla", "T\u00fcm sat\u0131rlar\u0131 paketin de\u011ferlerine d\u00f6nd\u00fcr\u00fcr. Ard\u0131ndan Kaydet d\u00fc\u011fmesine bas\u0131n.", "Otomatik", "\u00dcst",
            "Sol", "Sa\u011f", "Ortada", "G\u00f6stergelerin konumu",
            "iPhone d\u00f6n\u00fc\u015f kart\u0131n\u0131, var\u0131\u015f saatini ve levhay\u0131 nereye koyar. Ard\u0131ndan CarPlay yeniden ba\u011flan\u0131r.", "Radyo ve paket", "HMI s\u00fcr\u00fcm\u00fc", "Skin",
            "Koruma \u015falteri", "Att\u0131 - her \u015fey bekliyor", "Atmad\u0131", "Ok verileri iletildi",
            "iPhone'dan par\u00e7a", "Kapak resmi", "Panele sunuldu", "Resim dosyas\u0131 var, sunulmad\u0131",
            "Resim dosyas\u0131 yok", "Men\u00fc hatalar\u0131", "Yenile", "G\u00fcnl\u00fckleri karta kaydet",
            "G\u00fcnl\u00fckler kaydediliyor, kart\u0131 \u00e7\u0131karmay\u0131n.", "Karta kaydedildi: logs-from-menu /", "Kart bulunamad\u0131. Kart\u0131 tak\u0131n ve yeniden bas\u0131n.", "Karta yaz\u0131lam\u0131yor. Kart\u0131 b\u0131rak\u0131n ve radyoyu yeniden ba\u015flat\u0131n.",
            "De\u011fi\u015fti \u00b7 l\u00fctfen kaydedin", "Yaln\u0131zca radyo kapat\u0131lana kadar ge\u00e7erlidir", "Panel", "Ayarlar uygulanmad\u0131",
            "Geri", "Vazge\u00e7", "Vazge\u00e7 ve \u00e7\u0131k", "D\u00fczenlemeye devam et",
            "Bir ayar gerektirirse kaydetme, CarPlay'i k\u0131sa s\u00fcreli\u011fine yeniden ba\u011flar.", "Yard\u0131m", "Bilgi", "Yard\u0131m",
            "Veri yok", "Bu sayfada yard\u0131m yok", "Kapal\u0131", "A\u00e7\u0131k",
            "Kaydet", "Ge\u00e7erli se\u00e7im", "Ayarlar", "Kaydedilmemi\u015f de\u011fi\u015fiklikler"
        };
    }

    private static String[] uk() {
        return new String[] {
            "\u041c\u0443\u0437\u0438\u043a\u0430", "\u041a\u0430\u0440\u0442\u0430 \u043d\u0430 \u043f\u0430\u043d\u0435\u043b\u0456 \u043f\u0440\u0438\u043b\u0430\u0434\u0456\u0432", "\u0412\u0438\u0433\u043b\u044f\u0434, \u0447\u0430\u0441 \u043f\u0440\u0438\u0431\u0443\u0442\u0442\u044f, \u043c\u0456\u0441\u0446\u0435 \u0432\u043a\u0430\u0437\u0456\u0432\u043e\u043a, \u0444\u0440\u0430\u0433\u043c\u0435\u043d\u0442 \u043a\u0430\u0440\u0442\u0438", "\u0421\u0442\u0440\u0456\u043b\u043a\u0438 \u0439 \u0442\u0435\u043a\u0441\u0442\u0438",
            "\u0421\u0442\u0440\u0456\u043b\u043a\u0438 \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0438 \u043f\u043e\u0440\u0443\u0447 \u0456\u0437 \u043a\u0430\u0440\u0442\u043e\u044e \u0442\u0430 \u0457\u0445\u043d\u0456\u0439 \u0442\u0435\u043a\u0441\u0442", "\u0422\u0440\u0435\u043a, \u043e\u0431\u043a\u043b\u0430\u0434\u0438\u043d\u043a\u0430, CarPlay \u043d\u0430 \u0435\u043a\u0440\u0430\u043d\u0456 MEDIA", "\u041a\u043d\u043e\u043f\u043a\u0438 \u043d\u0430 \u043a\u0435\u0440\u043c\u0456", "\u0417\u043c\u0456\u043d\u0430 \u0432\u0438\u0433\u043b\u044f\u0434\u0443 \u043a\u0430\u0440\u0442\u0438, \u043c\u0430\u0441\u0448\u0442\u0430\u0431",
            "\u0417\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u043d\u044f \u0456 \u0448\u0432\u0438\u0434\u043a\u0456\u0441\u0442\u044c", "\u0428\u043b\u044f\u0445 \u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u043d\u044f, \u043a\u0430\u0434\u0440\u0456\u0432 \u0437\u0430 \u0441\u0435\u043a\u0443\u043d\u0434\u0443", "\u0406\u043d\u0444\u043e\u0440\u043c\u0430\u0446\u0456\u044f", "\u0421\u0442\u0430\u043d \u0456 \u0432\u0435\u0440\u0441\u0456\u044f, \u043d\u0430\u043b\u0430\u0448\u0442\u043e\u0432\u0443\u0432\u0430\u0442\u0438 \u043d\u0456\u0447\u043e\u0433\u043e",
            "\u0412\u0438\u043c\u043a.: \u043a\u0430\u0440\u0442\u0438 \u043d\u0435\u043c\u0430\u0454, \u0441\u0442\u0440\u0456\u043b\u043a\u0438 \u0439 \u0442\u0435\u043a\u0441\u0442\u0438 \u0437\u0430\u043b\u0438\u0448\u0430\u044e\u0442\u044c\u0441\u044f. \u041f\u043e\u0442\u0456\u043c \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0430 \u0437\u043d\u043e\u0432\u0443 \u043f\u0456\u0434\u043a\u043b\u044e\u0447\u0438\u0442\u044c CarPlay.", "\u0412\u0438\u0433\u043b\u044f\u0434 \u043a\u0430\u0440\u0442\u0438", "\u0422\u0430\u043a\u043e\u0436 \u043a\u043d\u043e\u043f\u043a\u043e\u044e OK \u043d\u0430 \u043a\u0435\u0440\u043c\u0456.", "\u0406\u0437 \u0432\u043a\u0430\u0437\u0456\u0432\u043a\u0430\u043c\u0438",
            "\u041b\u0438\u0448\u0435 \u043a\u0430\u0440\u0442\u0430", "\u041a\u043e\u043b\u044c\u043e\u0440\u0438 \u043a\u0430\u0440\u0442\u0438", "\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u043d\u043e: \u044f\u043a \u0430\u0432\u0442\u043e\u043c\u043e\u0431\u0456\u043b\u044c (\u0434\u0435\u043d\u043d\u0438\u0439/\u043d\u0456\u0447\u043d\u0438\u0439 \u0440\u0435\u0436\u0438\u043c, \u0442\u0430\u043a\u043e\u0436 \u0443 \u0442\u0443\u043d\u0435\u043b\u0456), \u044f\u043a \u0448\u0442\u0430\u0442\u043d\u0430 \u043a\u0430\u0440\u0442\u0430.", "\u0417\u0430\u0432\u0436\u0434\u0438 \u0441\u0432\u0456\u0442\u043b\u0430",
            "\u0417\u0430\u0432\u0436\u0434\u0438 \u0442\u0435\u043c\u043d\u0430", "\u0410\u0432\u0442\u043e \u043d\u0430\u043f\u0440\u044f\u043c\u0443 (DSI)", "\u0422\u0435\u0441\u0442 \u043a\u043e\u043b\u044c\u043e\u0440\u0456\u0432", "\u0427\u0430\u0441 \u043f\u0440\u0438\u0431\u0443\u0442\u0442\u044f",
            "\u041b\u0438\u0448\u0435 \u0443 \u0432\u0438\u0433\u043b\u044f\u0434\u0456 \u0437 \u0432\u043a\u0430\u0437\u0456\u0432\u043a\u0430\u043c\u0438.", "\u0417\u043d\u0430\u043a \u043e\u0431\u043c\u0435\u0436\u0435\u043d\u043d\u044f \u0448\u0432\u0438\u0434\u043a\u043e\u0441\u0442\u0456", "\u041c\u0430\u043b\u044e\u0454 \u0442\u0435\u043b\u0435\u0444\u043e\u043d, \u044f\u043a\u0449\u043e \u0446\u0435 \u0432\u043c\u0456\u0454 \u0439\u043e\u0433\u043e \u0437\u0430\u0441\u0442\u043e\u0441\u0443\u043d\u043e\u043a \u043a\u0430\u0440\u0442. \u0414\u043b\u044f \u0430\u0432\u0442\u043e\u043c\u043e\u0431\u0456\u043b\u0456\u0432 \u0431\u0435\u0437 \u0440\u043e\u0437\u043f\u0456\u0437\u043d\u0430\u0432\u0430\u043d\u043d\u044f \u0437\u043d\u0430\u043a\u0456\u0432.", "\u041c\u0456\u0441\u0446\u0435 \u0432\u043a\u0430\u0437\u0456\u0432\u043e\u043a",
            "\u041b\u0438\u0448\u0435 \u0443 \u0432\u0438\u0433\u043b\u044f\u0434\u0456 \u0437 \u0432\u043a\u0430\u0437\u0456\u0432\u043a\u0430\u043c\u0438. Waze \u0437\u0430\u0432\u0436\u0434\u0438 \u043f\u043e\u043a\u0430\u0437\u0443\u0454 \u0457\u0445 \u0443\u0433\u043e\u0440\u0456.", "\u041f\u0456\u0441\u043b\u044f \u0437\u0431\u0435\u0440\u0435\u0436\u0435\u043d\u043d\u044f \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0430 \u0437\u043d\u043e\u0432\u0443 \u043f\u0456\u0434\u043a\u043b\u044e\u0447\u0438\u0442\u044c CarPlay.", "\u0421\u0442\u0440\u0456\u043b\u043a\u0438 \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0438", "\u0421\u0442\u0440\u0456\u043b\u043a\u0430 \u043f\u043e\u0432\u043e\u0440\u043e\u0442\u0443 \u0439 \u0432\u0456\u0434\u0441\u0442\u0430\u043d\u044c, \u0442\u0430\u043a\u043e\u0436 \u0431\u0435\u0437 \u043a\u0430\u0440\u0442\u0438 \u043d\u0430 \u043f\u0440\u0438\u043b\u0430\u0434\u0430\u0445.",
            "\u0422\u0435\u043a\u0441\u0442 \u0431\u0456\u043b\u044f \u0441\u0442\u0440\u0456\u043b\u043a\u0438", "\u0429\u043e \u043f\u043e\u043a\u0430\u0437\u0443\u0454 \u0440\u044f\u0434\u043e\u043a \u043f\u043e\u0440\u0443\u0447 \u0437\u0456 \u0441\u0442\u0440\u0456\u043b\u043a\u043e\u044e.", "\u0412\u043a\u0430\u0437\u0456\u0432\u043a\u0430", "\u041d\u0430\u0441\u0442\u0443\u043f\u043d\u0430 \u0432\u0443\u043b\u0438\u0446\u044f",
            "\u041f\u043e\u0442\u043e\u0447\u043d\u0430 \u0432\u0443\u043b\u0438\u0446\u044f", "\u0414\u043e\u0432\u0433\u0456 \u0442\u0435\u043a\u0441\u0442\u0438", "\u041f\u043e \u0447\u0435\u0440\u0437\u0456: \u0442\u0435\u043a\u0441\u0442 \u0447\u0430\u0441\u0442\u0438\u043d\u0430\u043c\u0438, \u043a\u043e\u0436\u043d\u0430 \u043f\u043e 3 \u0441\u0435\u043a\u0443\u043d\u0434\u0438.", "CarPlay \u043d\u0430 \u0435\u043a\u0440\u0430\u043d\u0456 MEDIA",
            "MEDIA \u0442\u0430 USB \u0431\u0435\u0437 \u0444\u043b\u0435\u0448\u043a\u0438 \u043f\u043e\u043a\u0430\u0437\u0443\u044e\u0442\u044c \u0442\u0440\u0435\u043a \u0437 iPhone \u0456 \u043a\u0435\u0440\u0443\u044e\u0442\u044c \u043d\u0438\u043c.", "\u0417\u043c\u0456\u043d\u0430 \u0432\u0438\u0433\u043b\u044f\u0434\u0443 \u043a\u043d\u043e\u043f\u043a\u043e\u044e OK", "\u041f\u0435\u0440\u0435\u043c\u0438\u043a\u0430\u0454 \u043c\u0456\u0436 \u043a\u0430\u0440\u0442\u043e\u044e \u0437 \u0432\u043a\u0430\u0437\u0456\u0432\u043a\u0430\u043c\u0438 \u0442\u0430 \u043b\u0438\u0448\u0435 \u043a\u0430\u0440\u0442\u043e\u044e.", "\u0423\u0442\u0440\u0438\u043c\u0443\u0432\u0430\u0442\u0438",
            "\u041d\u0430\u0442\u0438\u0441\u043d\u0443\u0442\u0438 \u0434\u0432\u0456\u0447\u0456", "\u041c\u0430\u0441\u0448\u0442\u0430\u0431 \u043a\u0430\u0440\u0442\u0438 \u0437 \u043a\u0435\u0440\u043c\u0430", "\u041c\u0430\u0441\u0448\u0442\u0430\u0431 \u0437 \u043a\u0435\u0440\u043c\u0430 \u043c\u0430\u0441\u0448\u0442\u0430\u0431\u0443\u0454 \u043a\u0430\u0440\u0442\u0443 iPhone. \u041f\u0440\u0430\u0446\u044e\u0454 \u0437 Apple \u041a\u0430\u0440\u0442\u0430\u043c\u0438 \u0442\u0430 Google \u041a\u0430\u0440\u0442\u0430\u043c\u0438, \u043d\u0435 \u0437 Waze.", "\u0417\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u043d\u044f \u043d\u0430\u043f\u0440\u044f\u043c\u0443, \u0431\u0435\u0437 \u043f\u0435\u0440\u0435\u0442\u0432\u043e\u0440\u0435\u043d\u043d\u044f",
            "\u041d\u0430\u0439\u043c\u0435\u043d\u0448\u0435 \u043d\u0430\u0432\u0430\u043d\u0442\u0430\u0436\u0435\u043d\u043d\u044f \u043d\u0430 \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0443. \u041f\u043e\u0432\u0435\u0440\u0442\u0430\u0454\u0442\u044c\u0441\u044f \u0441\u0430\u043c\u0430, \u044f\u043a\u0449\u043e \u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u043d\u044f \u043d\u0430\u0434\u0442\u043e \u0447\u0430\u0441\u0442\u043e \u043e\u0431\u0440\u0438\u0432\u0430\u0454\u0442\u044c\u0441\u044f.", "\u041a\u0430\u0434\u0440\u0456\u0432 \u0437\u0430 \u0441\u0435\u043a\u0443\u043d\u0434\u0443", "\u041c\u0435\u043d\u0448\u0435 \u043a\u0430\u0434\u0440\u0456\u0432 \u0440\u043e\u0437\u0432\u0430\u043d\u0442\u0430\u0436\u0443\u0454 \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0443. \u041f\u043e\u0442\u0456\u043c \u0432\u043e\u043d\u0430 \u0437\u043d\u043e\u0432\u0443 \u043f\u0456\u0434\u043a\u043b\u044e\u0447\u0438\u0442\u044c CarPlay.", "\u0415\u043a\u0440\u0430\u043d \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0438: \u043c\u0430\u0441\u0448\u0442\u0430\u0431 (%, iOS 26+)",
            "\u041b\u0438\u0448\u0435 \u0437 iOS 26: \u043d\u0430 \u0435\u043a\u0440\u0430\u043d\u0456 \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0438 \u0432\u043c\u0456\u0449\u0443\u0454\u0442\u044c\u0441\u044f \u0431\u0456\u043b\u044c\u0448\u0435. \u041f\u0456\u0441\u043b\u044f \u0446\u044c\u043e\u0433\u043e CarPlay \u043f\u0456\u0434\u043a\u043b\u044e\u0447\u0430\u0454\u0442\u044c\u0441\u044f \u0437\u043d\u043e\u0432\u0443.", "\u041f\u0440\u043e\u043f\u043e\u043d\u0443\u0432\u0430\u0442\u0438 CarPlay \u043f\u0440\u0438\u043b\u0430\u0434\u0430\u043c", "\u0424\u0440\u0430\u0433\u043c\u0435\u043d\u0442 \u043a\u0430\u0440\u0442\u0438", "\u0417\u0432\u0438\u0447\u0430\u0439\u043d\u0438\u0439",
            "\u0410\u0432\u0442\u043e\u043c\u043e\u0431\u0456\u043b\u044c \u043f\u043e \u0446\u0435\u043d\u0442\u0440\u0443", "\u0411\u0456\u043b\u044c\u0448\u0435 \u043a\u0430\u0440\u0442\u0438", "\u041f\u043e \u0446\u0435\u043d\u0442\u0440\u0443, \u0431\u0456\u043b\u044c\u0448\u0435", "\u0411\u0456\u043b\u044c\u0448\u0435 \u043a\u0430\u0440\u0442\u0438 +",
            "\u041f\u043e \u0446\u0435\u043d\u0442\u0440\u0443, \u0431\u0456\u043b\u044c\u0448\u0435 +", "\u0412\u0435\u0440\u0445\u043d\u0456\u0439 \u043a\u0440\u0430\u0439 \u043a\u0430\u0440\u0442\u0438", "iPhone \u0440\u043e\u0437\u043c\u0456\u0449\u0443\u0454 \u0437\u043d\u0430\u043a \u0456 \u0434\u0430\u043d\u0456 \u043d\u0438\u0436\u0447\u0435 \u0446\u044c\u043e\u0433\u043e \u0440\u044f\u0434\u043a\u0430. \u041f\u0456\u0441\u043b\u044f \u0446\u044c\u043e\u0433\u043e CarPlay \u043f\u0456\u0434\u043a\u043b\u044e\u0447\u0430\u0454\u0442\u044c\u0441\u044f \u0437\u043d\u043e\u0432\u0443.", "\u041d\u0438\u0436\u043d\u0456\u0439 \u043a\u0440\u0430\u0439 \u043a\u0430\u0440\u0442\u0438",
            "iPhone \u0437\u0430\u043b\u0438\u0448\u0430\u0454 \u0441\u0442\u0456\u043b\u044c\u043a\u0438 \u0440\u044f\u0434\u043a\u0456\u0432 \u0432\u0456\u043b\u044c\u043d\u0438\u043c\u0438 \u0432\u043d\u0438\u0437\u0443. \u041f\u0456\u0441\u043b\u044f \u0446\u044c\u043e\u0433\u043e CarPlay \u043f\u0456\u0434\u043a\u043b\u044e\u0447\u0430\u0454\u0442\u044c\u0441\u044f \u0437\u043d\u043e\u0432\u0443.", "\u0417\u0432\u0438\u0447\u0430\u0439\u043d\u0438\u0439", "\u041d\u0430\u0432\u043f\u0430\u043a\u0438", "\u0412\u0438\u043c\u043a.",
            "\u041f\u043e \u0447\u0435\u0440\u0437\u0456", "\u041e\u0434\u0438\u043d \u0440\u044f\u0434\u043e\u043a", "\u041d\u0430\u0437\u0432\u0430 \u0439 \u0432\u0438\u043a\u043e\u043d\u0430\u0432\u0435\u0446\u044c \u043d\u0430 \u043f\u0440\u0438\u043b\u0430\u0434\u0430\u0445", "\u0417\u0430\u043c\u0456\u0441\u0442\u044c \u0442\u0435\u043a\u0441\u0442\u0443 Apple CarPlay.",
            "\u041e\u0431\u043a\u043b\u0430\u0434\u0438\u043d\u043a\u0430 \u043d\u0430 \u043f\u0440\u0438\u043b\u0430\u0434\u0430\u0445", "\u041f\u043e\u0432\u0456\u0434\u043e\u043c\u043b\u044f\u0454 \u043f\u0440\u0438\u043b\u0430\u0434\u0430\u043c \u0434\u0436\u0435\u0440\u0435\u043b\u043e \u044f\u043a USB. \u041f\u043e\u0442\u0440\u0456\u0431\u043d\u0456 \u043d\u0430\u0437\u0432\u0430 \u0439 \u0432\u0438\u043a\u043e\u043d\u0430\u0432\u0435\u0446\u044c.", "\u041c\u043e\u0432\u0430 / Language", "\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u043d\u043e: \u043c\u043e\u0432\u0430 \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0438.",
            "\u0421\u043a\u0438\u043d\u0443\u0442\u0438 \u043d\u0430\u043b\u0430\u0448\u0442\u0443\u0432\u0430\u043d\u043d\u044f", "\u041f\u043e\u0432\u0435\u0440\u0442\u0430\u0454 \u0432\u0441\u0456 \u0440\u044f\u0434\u043a\u0438 \u0434\u043e \u0437\u043d\u0430\u0447\u0435\u043d\u044c \u043f\u0430\u043a\u0435\u0442\u0430. \u041f\u043e\u0442\u0456\u043c \u043d\u0430\u0442\u0438\u0441\u043d\u0456\u0442\u044c \u0417\u0431\u0435\u0440\u0435\u0433\u0442\u0438.", "\u0410\u0432\u0442\u043e\u043c\u0430\u0442\u0438\u0447\u043d\u043e", "\u0423\u0433\u043e\u0440\u0456",
            "\u041b\u0456\u0432\u043e\u0440\u0443\u0447", "\u041f\u0440\u0430\u0432\u043e\u0440\u0443\u0447", "\u041f\u043e \u0446\u0435\u043d\u0442\u0440\u0443", "\u0420\u043e\u0437\u0442\u0430\u0448\u0443\u0432\u0430\u043d\u043d\u044f \u043f\u043e\u043a\u0430\u0436\u0447\u0438\u043a\u0456\u0432",
            "\u0414\u0435 iPhone \u0440\u043e\u0437\u043c\u0456\u0449\u0443\u0454 \u043a\u0430\u0440\u0442\u043a\u0443 \u043f\u043e\u0432\u043e\u0440\u043e\u0442\u0443, \u0447\u0430\u0441 \u043f\u0440\u0438\u0431\u0443\u0442\u0442\u044f \u0456 \u0437\u043d\u0430\u043a. \u041f\u0456\u0441\u043b\u044f \u0446\u044c\u043e\u0433\u043e CarPlay \u043f\u0456\u0434\u043a\u043b\u044e\u0447\u0430\u0454\u0442\u044c\u0441\u044f \u0437\u043d\u043e\u0432\u0443.", "\u041c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0430 \u0439 \u043f\u0430\u043a\u0435\u0442", "\u0412\u0435\u0440\u0441\u0456\u044f HMI", "Skin",
            "\u0417\u0430\u0445\u0438\u0441\u043d\u0438\u0439 \u0432\u0438\u043c\u0438\u043a\u0430\u0447", "\u0421\u043f\u0440\u0430\u0446\u044e\u0432\u0430\u0432 - \u0443\u0441\u0435 \u0437\u0443\u043f\u0438\u043d\u0435\u043d\u043e", "\u041d\u0435 \u0441\u043f\u0440\u0430\u0446\u044e\u0432\u0430\u0432", "\u0414\u0430\u043d\u0456 \u0441\u0442\u0440\u0456\u043b\u043e\u043a \u043f\u0435\u0440\u0435\u0434\u0430\u043d\u043e",
            "\u0422\u0440\u0435\u043a \u0437 iPhone", "\u041e\u0431\u043a\u043b\u0430\u0434\u0438\u043d\u043a\u0430", "\u0417\u0430\u043f\u0440\u043e\u043f\u043e\u043d\u043e\u0432\u0430\u043d\u043e \u043f\u0440\u0438\u043b\u0430\u0434\u0430\u043c", "\u0424\u0430\u0439\u043b \u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u043d\u044f \u0454, \u043d\u0435 \u0437\u0430\u043f\u0440\u043e\u043f\u043e\u043d\u043e\u0432\u0430\u043d\u043e",
            "\u041d\u0435\u043c\u0430\u0454 \u0444\u0430\u0439\u043b\u0430 \u0437\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u043d\u044f", "\u041f\u043e\u043c\u0438\u043b\u043a\u0438 \u043c\u0435\u043d\u044e", "\u041e\u043d\u043e\u0432\u0438\u0442\u0438", "\u0417\u0431\u0435\u0440\u0435\u0433\u0442\u0438 \u0436\u0443\u0440\u043d\u0430\u043b\u0438 \u043d\u0430 \u043a\u0430\u0440\u0442\u043a\u0443",
            "\u0417\u0431\u0435\u0440\u0435\u0436\u0435\u043d\u043d\u044f \u0436\u0443\u0440\u043d\u0430\u043b\u0456\u0432, \u043d\u0435 \u0432\u0438\u0439\u043c\u0430\u0439\u0442\u0435 \u043a\u0430\u0440\u0442\u043a\u0443.", "\u0417\u0431\u0435\u0440\u0435\u0436\u0435\u043d\u043e \u043d\u0430 \u043a\u0430\u0440\u0442\u0446\u0456: logs-from-menu /", "\u041a\u0430\u0440\u0442\u043a\u0443 \u043d\u0435 \u0437\u043d\u0430\u0439\u0434\u0435\u043d\u043e. \u0412\u0441\u0442\u0430\u0432\u0442\u0435 \u043a\u0430\u0440\u0442\u043a\u0443 \u0439 \u043d\u0430\u0442\u0438\u0441\u043d\u0456\u0442\u044c \u0449\u0435 \u0440\u0430\u0437.", "\u041d\u0430 \u043a\u0430\u0440\u0442\u043a\u0443 \u043d\u0435 \u043c\u043e\u0436\u043d\u0430 \u0437\u0430\u043f\u0438\u0441\u0430\u0442\u0438. \u0417\u0430\u043b\u0438\u0448\u0442\u0435 \u0457\u0457 \u0442\u0430 \u043f\u0435\u0440\u0435\u0437\u0430\u043f\u0443\u0441\u0442\u0456\u0442\u044c \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0443.",
            "\u0417\u043c\u0456\u043d\u0435\u043d\u043e \u00b7 \u0437\u0431\u0435\u0440\u0435\u0436\u0456\u0442\u044c", "\u0414\u0456\u0454 \u043b\u0438\u0448\u0435 \u0434\u043e \u0432\u0438\u043c\u043a\u043d\u0435\u043d\u043d\u044f \u043c\u0430\u0433\u043d\u0456\u0442\u043e\u043b\u0438", "\u041f\u0440\u0438\u043b\u0430\u0434\u0438", "\u041d\u0430\u043b\u0430\u0448\u0442\u0443\u0432\u0430\u043d\u043d\u044f \u043d\u0435 \u0437\u0430\u0441\u0442\u043e\u0441\u043e\u0432\u0430\u043d\u043e",
            "\u041d\u0430\u0437\u0430\u0434", "\u0421\u043a\u0430\u0441\u0443\u0432\u0430\u0442\u0438", "\u0421\u043a\u0430\u0441\u0443\u0432\u0430\u0442\u0438 \u0439 \u0432\u0438\u0439\u0442\u0438", "\u041f\u0440\u043e\u0434\u043e\u0432\u0436\u0438\u0442\u0438 \u0440\u0435\u0434\u0430\u0433\u0443\u0432\u0430\u043d\u043d\u044f",
            "\u0417\u0431\u0435\u0440\u0435\u0436\u0435\u043d\u043d\u044f \u043d\u0430 \u043c\u0438\u0442\u044c \u043f\u0435\u0440\u0435\u043f\u0456\u0434\u043a\u043b\u044e\u0447\u0430\u0454 CarPlay, \u044f\u043a\u0449\u043e \u0446\u044c\u043e\u0433\u043e \u0432\u0438\u043c\u0430\u0433\u0430\u0454 \u043d\u0430\u043b\u0430\u0448\u0442\u0443\u0432\u0430\u043d\u043d\u044f.", "\u0414\u043e\u0432\u0456\u0434\u043a\u0430", "\u0406\u043d\u0444\u043e\u0440\u043c\u0430\u0446\u0456\u044f", "\u0414\u043e\u0432\u0456\u0434\u043a\u0430",
            "\u041d\u0435\u043c\u0430\u0454 \u0434\u0430\u043d\u0438\u0445", "\u041d\u0430 \u0446\u0456\u0439 \u0441\u0442\u043e\u0440\u0456\u043d\u0446\u0456 \u043d\u0435\u043c\u0430\u0454 \u0434\u043e\u0432\u0456\u0434\u043a\u0438", "\u0412\u0438\u043c\u043a.", "\u0423\u0432\u0456\u043c\u043a.",
            "\u0417\u0431\u0435\u0440\u0435\u0433\u0442\u0438", "\u041f\u043e\u0442\u043e\u0447\u043d\u0438\u0439 \u0432\u0438\u0431\u0456\u0440", "\u041d\u0430\u043b\u0430\u0448\u0442\u0443\u0432\u0430\u043d\u043d\u044f", "\u041d\u0435\u0437\u0431\u0435\u0440\u0435\u0436\u0435\u043d\u0456 \u0437\u043c\u0456\u043d\u0438"
        };
    }
}
