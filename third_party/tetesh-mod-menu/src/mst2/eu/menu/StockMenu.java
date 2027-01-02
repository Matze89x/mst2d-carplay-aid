/* Part of the menu of this project, written for mst2d-carplay-aid (no part of https://github.com/tetesh/mst2-delphi-mod). It lives in this
 * folder because it is compiled together with files taken from there.
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

import java.util.ArrayList;

/** 0.5.2.15: what the menu shows inside the radio's own App-Connect settings page, without any part of the radio in it.
 *
 * The pages and rows come from MenuCatalog, so this menu and the older page behind the tile in the main menu cannot drift apart.
 * A choice acts at once: there is no Save and no Discard. StockPage draws the rows with copies of a row of the radio. */
final class StockMenu {
    static final int HEAD = 0, VALUE = 1, GO = 2, SWITCH = 3, CHOICE = 4, ACTION = 5, PICK = 6;
    static final String HOME = "", EDIT = "edit:", ASK_RESET = "ask:reset";

    static final class Row {
        final String id, text, value;
        final int style;
        final boolean on, enabled;
        final String[] item;

        Row(String id, String text, String value, int style, boolean on, boolean enabled, String[] item) {
            this.id = id; this.text = text; this.value = value; this.style = style; this.on = on; this.enabled = enabled; this.item = item;
        }

        /** a row the finger can use */
        boolean selectable() { return enabled && style >= GO; }

        /** a setting that cannot be changed now: shown grey, like a locked row of the radio */
        boolean locked() { return !enabled && style >= GO; }

        boolean same(Row other) {
            return other != null && id.equals(other.id) && text.equals(other.text) && value.equals(other.value) && style == other.style
                    && on == other.on && enabled == other.enabled;
        }
    }

    /** the world behind the menu; the test gives its own */
    interface Env {
        String get(String id);
        /** stores the value and makes it count at once; false: it could not be stored */
        boolean set(String id, String value);
        boolean reset();
        /** 0.5.3.14: one zoom step for the phone's map in the cluster, above 0 in, below 0 out */
        void zoom(int steps);
        boolean editable(String id);
        /** a value of the information page, null: not known */
        String info(String id);
        String text(String key);
    }

    private final Env env;
    private final ArrayList way = new ArrayList();
    private String page = HOME;
    private boolean wentBack;

    StockMenu(Env env) { this.env = env; }

    void open() { way.clear(); page = HOME; wentBack = false; }

    String page() { return page; }

    boolean home() { return HOME.equals(page); }

    boolean wentBack() { return wentBack; }

    /** the title of the page, null on the radio's own page (its title stays) */
    String title() {
        if (home()) return null;
        if (ASK_RESET.equals(page)) return env.text("setting.reset");
        if (page.startsWith(EDIT)) {
            String[] item = item(page.substring(EDIT.length()));
            return item == null ? null : env.text(item[1]);
        }
        return env.text(MenuCatalog.title(page));
    }

    /** one page back; false: already on the radio's own page */
    boolean back() {
        if (way.isEmpty()) return false;
        page = (String) way.remove(way.size() - 1);
        wentBack = true;
        return true;
    }

    private void go(String next) { way.add(page); page = next; wentBack = false; }

    Row[] rows() {
        ArrayList out = new ArrayList();
        if (home()) {
            out.add(new Row(MenuCatalog.ROOT, env.text(MenuCatalog.title(MenuCatalog.ROOT)), "", GO, false, true, null));
        } else if (ASK_RESET.equals(page)) {      // one press alone must not throw every setting away
            out.add(new Row("reset.yes", env.text("setting.reset"), "", ACTION, false, true, null));
            out.add(new Row("reset.no", env.text("ui.back"), "", ACTION, false, true, null));
        } else if (page.startsWith(EDIT)) {
            String id = page.substring(EDIT.length());
            String[] choices = MenuSettings.choices(id);
            String now = env.get(id);
            for (int i = 0; choices != null && i < choices.length; i++) {
                out.add(new Row(choices[i], env.text("choice." + choices[i]), "", PICK, choices[i].equals(now), env.editable(id), null));
            }
        } else {
            String group = "";
            for (int i = 0; i < MenuCatalog.ITEMS.length; i++) {
                String[] item = MenuCatalog.ITEMS[i];
                if (!page.equals(item[0])) continue;
                if (!group.equals(item[5])) {
                    group = item[5];
                    if (group.length() != 0) out.add(new Row("head." + group, env.text(group), "", HEAD, false, false, null));
                }
                out.add(row(item));
            }
        }
        return (Row[]) out.toArray(new Row[out.size()]);
    }

    private Row row(String[] item) {
        String kind = item[2], id = item[3], label = env.text(item[1]);
        if ("page".equals(kind)) return new Row(id, label, "", GO, false, true, item);
        if ("reset".equals(kind)) return new Row(id, label, "", ACTION, false, true, item);
        if ("zoom".equals(kind)) return new Row(id, label, "", ACTION, false, !"x".equals(env.get("settings.zoom")), item);      // grey while the zoom is switched off
        if ("toggle".equals(kind)) return new Row(id, label, "", SWITCH, "true".equals(env.get(id)), env.editable(id), item);
        if ("choice".equals(kind)) {
            String now = env.get(id);
            return new Row(id, label, now == null ? env.text("ui.no_data") : env.text("choice." + now), CHOICE, false, env.editable(id), item);
        }
        String value = env.info(id);
        return new Row(id, label, value == null || value.length() == 0 ? env.text("ui.no_data") : value, VALUE, false, false, item);
    }

    /** a press on a row; true: something changed and the page is to be drawn again */
    boolean tap(Row row) {
        if (row == null || !row.selectable()) return false;
        if (row.style == GO) {
            go(row.id);
            return true;
        }
        if (row.style == CHOICE) {
            go(EDIT + row.id);
            return true;
        }
        if (row.style == SWITCH) {
            env.set(row.id, row.on ? "false" : "true");
            return true;
        }
        if (row.style == ACTION && row.id.startsWith("zoom.")) {      // 0.5.3.14: acts at once, the page stays
            env.zoom("zoom.in".equals(row.id) ? 1 : -1);
            return false;
        }
        if (row.style == ACTION) {
            if (!ASK_RESET.equals(page)) {
                go(ASK_RESET);
                return true;
            }
            if ("reset.yes".equals(row.id)) env.reset();
            back();
            return true;
        }
        if (row.style == PICK && page.startsWith(EDIT)) {
            env.set(page.substring(EDIT.length()), row.id);
            back();      // like a list that closes after the choice
            return true;
        }
        return false;
    }

    private static String[] item(String id) {
        for (int i = 0; i < MenuCatalog.ITEMS.length; i++) if (id.equals(MenuCatalog.ITEMS[i][3])) return MenuCatalog.ITEMS[i];
        return null;
    }
}
