/* Part of the menu of this project, written for mst2d-carplay-aid. It lives in this folder because it is compiled together with files taken from
 * https://github.com/tetesh/mst2-delphi-mod and takes the place of a file of the same name there (same interface, own content).
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.util.Hashtable;

/* One settings draft of the menu.
 *
 * The parts of this project read their options from small files, the RAM copy /dev/shmem/mst2-eu-<name> first, the copy in the own folder
 * /extbin/apps/mst2-eu-carplay-maps/<name> second (docs/SCHALTER.md). The menu never writes to /extbin. Save does two things:
 *   1. it writes the RAM files, so the change works at once. What the phone hears only when it connects (NEEDS_CONNECTION) makes the menu ask the radio to
 *      end the connection and start it again (takeReconnect);
 *   2. it writes all values to /persistence/mst2-eu-menu.conf; restore() puts them back into the RAM files at every start of the HMI.
 * The uninstall removes that file. No restart is needed or requested. */
public final class MenuSettings {
    static final String IDLE = "idle", CHECKING = "checking", SAVING = "saving", STOPPING = "stopping", APPLYING = "applying",
            RESTARTING = "restarting", STAGED = "staged", RECOVERY = "recovery", MANUAL = "manual",
            APPLIED_PENDING = "applied-pending", RESTART_REQUESTED = "restart-requested", ERROR = "error";

    static final int TOGGLE = 0, CHOICE = 1, PRESENCE = 2, VIEW = 3, FPS = 4, TEXTS = 5;
    private static final String[] LAYOUTS = {"t", "l", "r"};
    /* The zoom keys of the steering wheel: normal, the other way round, off (dcc_zoom.h). */
    private static final String[] ZOOMS = {"n", "u", "x"};
    /* What the phone is told about the display (dcc_display.h, read at the next connection): w = as installed, k = middle part only for the vehicle,
     * v = a larger display in millimetres (smaller writing, more map), z = both, s = a still larger one (most map), y = that with the middle part. w removes the RAM file, the installed file counts again.
     * The file names the view by its place in this list ("view=1"), never a size: the size comes from the cluster of the car (beta.38). */
    private static final String[] VIEWS = {"w", "k", "v", "z", "s", "y"};      // 0.5.1: s = most map, y = that with the middle part (the place in the list is the number in the file)
    /* beta.49: the picture row where the area for the phone's sign and displays begins (dcc_display_top): auto = 60 (0.5.1.10, was 52; until 0.5.2.7 it was 108 with the sign on) on the 12.3" cluster
     * and 38 on the 10.25" one; a number = that row. The same row in every view. Many numbers share a first character, so meaning() takes the whole word. */
    private static final String[] TOPS = {"auto", "0", "20", "40", "60", "80", "100", "120", "140", "160"};
    /* Pictures per second the phone is asked for; in the same file as the view, whose first line names both: "# view=w fps=10". Without an own choice the
     * line says "fps=auto" and the file has no rate: the rate then follows the cluster and the way of the picture (rate()). */
    private static final String[] RATES = {"10", "12", "15", "20"};
    /* 0.5.2.3: display scaling of the radio's own screen in per cent (dcc_mainscale.h): the phone is told a larger size in millimetres, the pixels stay.
     * Only iOS 26 and later react. 100 = as from the factory. The whole word counts, as with the edges. Idea: xPaiiN/mst2-carplay-vc (MIT). */
    /* 0.5.2.4: where the phone puts its turn card, arrival time and sign (dcc_display_side): auto = as before, l = left, p = middle, r = right. */
    /* 0.5.3.21: one row for the place of the phone's displays: b = small (between the dials, every view of the cluster shows it), f = large (the wide area of
     * the full map view), l / r = left / right half, x = off (the phone draws the map alone). "auto" and "p" of earlier versions count as b. */
    private static final String[] SIDES = {"b", "f", "l", "r", "x"};
    private static final String[] SCALES = {"100", "110", "115", "120", "125"};
    /* 0.5.1.8: was "20". Two cars with the 12.3" cluster measured it: the factory encoder passes on about 10 to 12 pictures a second, whatever the phone sends;
     * with 16 to 20 from the phone the decoder worked 50 to 71 % of the time and the picture had 32 to 54 gaps above 0.2 s in two minutes, with 8 to 12 it
     * was 19 to 24 % and 0 to 7 gaps. */
    static final String RATE = "12";      // the rate without an own choice through the factory encoder, both clusters; with the picture directly see rate()
    /* Which cluster the car has, written by the video part once the factory encoder has run (dcc_aid.h): "1" = 12.3", "2" = 10.25". The first file that
     * holds a digit decides; none = not known yet, treated as the 12.3" one (the same rule as in the CarPlay part). */
    static String[] aidFiles = {"/dev/shmem/mst2-eu-aid", "/persistence/mst2-eu-aid"};
    static int aid() {
        for (int i = 0; i < aidFiles.length; i++) {
            String text = head(new File(aidFiles[i]));
            if ("1".equals(text)) return 1;
            if ("2".equals(text)) return 2;
        }
        return 1;
    }
    /** Pictures per second that apply without an own choice, for the cluster of this car and the way of the picture (the same rule as dcc_display_for):
     *  12 through the factory encoder (it passes on no more) on both clusters; with the picture directly 20 on the 12.3" cluster and 15 on the 10.25" one. */
    static String rate() { return !new File(ramDir, "mst2-eu-feat-direct").exists() ? RATE : aid() != 2 ? "20" : "15"; }
    /* Long texts in the cluster: their parts in turn, or one line. */
    private static final String[] LONG_TEXTS = {"a", "e"};
    /* 0.5.2.13: when the turn arrow appears (std = 200 to 500 m by speed, early = twice as far, next = always the next maneuver) and whether the symbol
     * "follow the road" is shown while the maneuver is far (always, only from 5 / 3 / 1 km on, never). Read by ArrowChain of the HMI bundle. */
    private static final String[] TURNS = {"std", "early", "next"}, FOLLOWS = {"always", "5km", "3km", "1km", "never"};
    /* How the instruction cards come back after the map alone (dcc_mapurl.h): s = the phone is asked once and draws the card with its next announcement (seen in the
     * car), q = asked twice, with another place of the card first, so that it may come sooner (experiment). */
    /* What the phone draws in the cluster: c = the map with its instruction cards, m = the map alone. */
    /* 0.5.2.10: auto = the map alone while the radio shows its own arrows, else the map with the cards (AutoView of the HMI bundle decides, the receiver part reads
     * its RAM file cards.auto). */
    private static final String[] MAP_VIEWS = {"c", "m", "auto"};
    /* The OK key of the steering wheel changes between the two (ViewKey): h = held, d = pressed twice, x = not at all. */
    private static final String[] VIEW_KEYS = {"h", "d", "x"};
    /* The text beside the arrow: g = the whole instruction, j = the next street, o = the current street. One row, two files (feat-fulltext, feat-turnto). */
    private static final String[] TEXT_KINDS = {"g", "j", "o"};
    /* id, option file name, kind, value for true (or default choice), value for false, default ("true"/"false" or a choice), fixed copy in the own folder */
    static final String MAP_VIEW = "settings.mapview", TEXT_ROW = "settings.text";
    static final Object[][] TABLE = {
        {MAP_VIEW, "cards.mode", new Integer(CHOICE), "auto", null, "auto", Boolean.TRUE},
        {"settings.layout", "layout.mode", new Integer(CHOICE), "t", null, "t", Boolean.TRUE},
        {"settings.eta", "eta.mode", new Integer(TOGGLE), "1", "0", "true", Boolean.TRUE},
        /* 0.5.2.9: the speed limit sign of the phone is no choice any more (the radio and the car show their own); the hook always asks the phone for "no sign" */
        {"settings.cluster", "carplay.cluster", new Integer(TOGGLE), "on", "off", "true", Boolean.TRUE},
        {"settings.view", "display.conf", new Integer(VIEW), "w", null, "w", Boolean.FALSE},
        {"settings.top", "feat-top", new Integer(CHOICE), "auto", null, "auto", Boolean.FALSE},
        /* 0.5.1.10: picture rows kept free at the lower edge (dcc_display_bottom); the same words as the upper edge */
        {"settings.bottom", "feat-bottom", new Integer(CHOICE), "auto", null, "auto", Boolean.FALSE},
        {"settings.side", "feat-side", new Integer(CHOICE), "b", null, "b", Boolean.FALSE},
        {"settings.mainscale", "feat-mainscale", new Integer(CHOICE), "100", null, "100", Boolean.FALSE},
        {"settings.fps", "display.conf", new Integer(FPS), RATE, null, RATE, Boolean.FALSE},
        {"settings.view_key", "feat-viewkey", new Integer(CHOICE), "h", null, "h", Boolean.FALSE},
        {"settings.zoom", "feat-zoom", new Integer(CHOICE), "n", null, "n", Boolean.FALSE},
        {"settings.arrows", "feat-arrows", new Integer(TOGGLE), "1", "0", "true", Boolean.FALSE},
        {TEXT_ROW, "feat-fulltext", new Integer(TEXTS), "g", null, "g", Boolean.FALSE},
        {"settings.long_text", "feat-lines", new Integer(CHOICE), "a", null, "a", Boolean.FALSE},
        {"settings.turn_when", "feat-turnwhen", new Integer(CHOICE), "std", null, "std", Boolean.FALSE},
        {"settings.follow", "feat-follow", new Integer(CHOICE), "always", null, "always", Boolean.FALSE},
        {"settings.direct", "feat-direct", new Integer(PRESENCE), null, null, "false", Boolean.FALSE},
    };

    private static final String TURNTO = "mst2-eu-feat-turnto";
    /* The phone hears these only when it connects: Save asks the radio to end the connection and start it again. */
    private static final String[] NEEDS_CONNECTION = {"settings.cluster", "settings.view", "settings.fps", "settings.top", "settings.bottom", "settings.side", "settings.mainscale"};

    static String ramDir = "/dev/shmem", fixedDir = "/extbin/apps/mst2-eu-carplay-maps", store = "/persistence/mst2-eu-menu.conf";

    private final Hashtable installed = new Hashtable();
    private final Hashtable draft = new Hashtable();
    private String error;
    private boolean reconnect;

    private MenuSettings() {
        for (int i = 0; i < TABLE.length; i++) {
            String value = effective(TABLE[i]);
            installed.put(TABLE[i][0], value);
            draft.put(TABLE[i][0], value);
        }
    }

    static MenuSettings open(Object snapshot) {
        return new MenuSettings();
    }

    static String[] choices(String id) {
        return "settings.layout".equals(id) ? LAYOUTS : "settings.zoom".equals(id) ? ZOOMS : "settings.long_text".equals(id) ? LONG_TEXTS : "settings.turn_when".equals(id) ? TURNS : "settings.follow".equals(id) ? FOLLOWS
            : "settings.view".equals(id) ? VIEWS : "settings.top".equals(id) || "settings.bottom".equals(id) ? TOPS : "settings.mainscale".equals(id) ? SCALES : "settings.side".equals(id) ? SIDES : "settings.fps".equals(id) ? RATES : MAP_VIEW.equals(id) ? MAP_VIEWS
            : "settings.view_key".equals(id) ? VIEW_KEYS : TEXT_ROW.equals(id) ? TEXT_KINDS : new String[0];
    }

    private static Object[] row(String id) {
        for (int i = 0; i < TABLE.length; i++) if (TABLE[i][0].equals(id)) return TABLE[i];
        return null;
    }

    private static int kind(Object[] row) { return ((Integer) row[2]).intValue(); }

    private static File ram(Object[] row) { return new File(ramDir, "mst2-eu-" + row[1]); }

    /** The first characters of the file, lower case; null when there is no file. */
    private static String head(File file) {
        FileInputStream in = null;
        try {
            if (!file.isFile()) return null;
            in = new FileInputStream(file);
            byte[] data = new byte[16];
            int n = in.read(data);
            return n <= 0 ? "" : new String(data, 0, n, "ISO-8859-1").trim().toLowerCase();
        } catch (Throwable problem) {
            return null;
        } finally {
            if (in != null) try { in.close(); } catch (Throwable ignored) {}
        }
    }

    /** The menu value ("true"/"false" or a choice) a file content stands for; null when the content says nothing. */
    static String meaning(Object[] row, String content) {
        if (content == null || content.length() == 0) return null;
        char c = content.charAt(0);
        String name = (String) row[1];
        if (kind(row) == VIEW) {
            if (!content.startsWith("# view=") || content.length() < 8) return null;
            c = content.charAt(7);
        }
        if (kind(row) == FPS) {
            int at = content.indexOf(" fps="), end = at + 5;
            if (!content.startsWith("# view=") || at < 0) return null;
            while (end < content.length() && content.charAt(end) >= '0' && content.charAt(end) <= '9') end++;
            String rate = content.substring(at + 5, end);
            return valid(row, rate) ? rate : null;
        }
        if (kind(row) == CHOICE || kind(row) == VIEW) {
            String[] all = choices((String) row[0]);
            if ("feat-top".equals(name) || "feat-bottom".equals(name) || "feat-mainscale".equals(name)) {
                for (int i = 0; i < all.length; i++) if (all[i].equals(content)) return all[i];
                return null;
            }
            for (int i = 0; i < all.length; i++) if (all[i].charAt(0) == c) return all[i];
            return null;
        }
        if ("carplay.cluster".equals(name)) return content.startsWith("off") ? "false" : "true";
        if (name.startsWith("feat-")) return c == '0' ? "false" : "true";
        if (c == '1' || c == 'y' || c == 'j' || c == 't' || content.startsWith("on")) return "true";
        if (c == '0' || c == 'n' || c == 'f' || content.startsWith("of")) return "false";
        return null;
    }

    /** What the parts of the project see right now: RAM file, then the copy in the own folder, then the default. */
    static synchronized String effective(Object[] row) {
        if (kind(row) == PRESENCE) return ram(row).exists() ? "true" : "false";
        if (kind(row) == TEXTS) {
            String street = head(new File(ramDir, TURNTO)), whole = head(ram(row));
            return street != null && street.startsWith("c") ? "o" : whole != null && whole.startsWith("0") ? "j" : "g";
        }
        String value = meaning(row, head(ram(row)));
        if (value == null && ((Boolean) row[6]).booleanValue()) value = meaning(row, head(new File(fixedDir, (String) row[1])));
        return value == null ? (kind(row) == FPS ? rate() : (String) row[5]) : value;
    }

    /** The display file for a view and a rate; rate null = no own choice. It names no size: the native part takes the numbers of the cluster in this car and
     *  puts the view on them (dcc_display_view), so a file written before the cluster was recognised cannot carry the size of the other one. */
    static String display(String value, String rate) {
        int number = 0;
        for (int i = 0; i < VIEWS.length; i++) if (VIEWS[i].equals(value)) number = i;
        return "# view=" + value + " fps=" + (rate == null ? "auto" : rate) + "\nview=" + number + (rate == null ? "" : "\nfps=" + rate);
    }

    /** The file content for a menu value. */
    static String content(Object[] row, String value) {
        if (kind(row) == CHOICE) return value;
        return (String) row["true".equals(value) ? 3 : 4];
    }

    private static void write(File file, String text) throws Exception {
        FileOutputStream out = new FileOutputStream(file);
        try { out.write(text.getBytes("ISO-8859-1")); } finally { out.close(); }
    }

    /** The key of the steering wheel: from the instruction cards to the map alone, or back. The same setting as in the menu, so it is kept too. true: cards now. */
    public static synchronized boolean flipView() throws Exception {
        Object[] row = row(MAP_VIEW);
        String now = "c".equals(effective(row)) ? "m" : "c";
        apply(row, now);
        try { remember(MAP_VIEW, now); } catch (Throwable ignored) {}      // it counts until the radio is switched off
        return "c".equals(now);
    }

    /** One line of the store anew, the others as they are. */
    private static void remember(String id, String value) throws Exception {
        String text = stored(), start = id + "=";
        StringBuffer out = new StringBuffer();
        int at = 0;
        while (at < text.length()) {
            int end = text.indexOf('\n', at);
            if (end < 0) end = text.length();
            String line = text.substring(at, end);
            at = end + 1;
            if (line.length() > 0 && !line.startsWith(start) && !line.startsWith("settings.map=")) out.append(line).append('\n');
        }
        write(new File(store), out.append(start).append(value).append('\n').toString());
    }

    /** Rows the menu no longer has. 0.5.2.11: the language (always the one of the radio). 0.5.2.12: the three music switches (title and artist, cover,
     *  MEDIA screen are always on). 0.5.2.17: the map colours (they go by the car; "always dark" is a setting of CarPlay on the phone).
     *  0.5.2.18: the map view is "Automatic" for everybody once: what an earlier version kept under its old names (settings.map_view, settings.map) leaves the
     *  store, its RAM file stays; a choice made from now on is kept under the new name. What an earlier version kept for them is taken out of the store and their RAM files are removed, so a switch that
     *  was off is on again. Returns the text without those lines; never throws. */
    private static final String[][] GONE = {{"settings.language", "menu-language"}, {"settings.nowplaying", "feat-nowplaying"}, {"settings.cover", "feat-cover"}, {"settings.mediascreen", "feat-mediascreen"}, {"settings.night", "feat-night"}, {"settings.views", "feat-views"}, {"settings.map_view", null}, {"settings.map", null}};
    private static boolean gone(String line) {
        for (int i = 0; i < GONE.length; i++) if (line.startsWith(GONE[i][0] + "=")) return true;
        return false;
    }
    private static String forget(String text) {
        try {
            boolean any = false;
            for (int i = 0; i < GONE.length; i++) {
                if (GONE[i][1] != null) new File(ramDir, "mst2-eu-" + GONE[i][1]).delete();
                if (text.indexOf(GONE[i][0] + "=") >= 0) any = true;
            }
            if (!any) return text;
            StringBuffer out = new StringBuffer();
            int at = 0;
            while (at < text.length()) {
                int end = text.indexOf('\n', at);
                if (end < 0) end = text.length();
                String line = text.substring(at, end);
                at = end + 1;
                if (line.length() > 0 && !gone(line.trim())) out.append(line).append('\n');
            }
            write(new File(store), out.toString());
            return out.toString();
        } catch (Throwable ignored) {
            return text;
        }
    }

    private static String stored() {
        FileInputStream in = null;
        try {
            File file = new File(store);
            if (!file.isFile() || file.length() > 4096) return "";
            in = new FileInputStream(file);
            byte[] data = new byte[4096];
            int used = 0;
            while (used < data.length) { int n = in.read(data, used, data.length - used); if (n <= 0) break; used += n; }
            return new String(data, 0, used, "ISO-8859-1");
        } catch (Throwable problem) {
            return "";
        } finally {
            if (in != null) try { in.close(); } catch (Throwable ignored) {}
        }
    }

    /** 0.5.3.12, for the debug record only (mst2.eu.cluster.SettingsRecord): every row of the menu with the value that counts right now, also the rows nobody
     *  changed, one "id=value" per line, then the cluster this radio recognised. Fixed words and numbers only. Never throws. */
    public static synchronized String summary() {
        StringBuffer out = new StringBuffer();
        for (int i = 0; i < TABLE.length; i++) {
            String value;
            try { value = effective(TABLE[i]); } catch (Throwable problem) { value = "?"; }
            out.append(TABLE[i][0]).append('=').append(value).append('\n');
        }
        int aid;
        try { aid = aid(); } catch (Throwable problem) { aid = -1; }
        return out.append("aid=").append(aid).append('\n').toString();
    }

    /** Puts one value into its RAM file. */
    static synchronized void apply(Object[] row, String value) throws Exception {
        File file = ram(row);
        if (kind(row) == PRESENCE) {
            if ("true".equals(value)) { if (!file.exists()) write(file, "menu\n"); }
            else if (file.exists() && !file.delete()) throw new Exception("cannot remove " + file.getName());
            return;
        }
        if (kind(row) == VIEW || kind(row) == FPS) {      // two rows, one file: the other value is what the file says now
            String view = kind(row) == VIEW ? value : effective(row("settings.view")), rate = kind(row) == FPS ? value : effective(row("settings.fps"));
            boolean own = !rate().equals(rate);      // the rate that applies anyway is not written: it then goes on following the cluster and the way
            if (!"w".equals(view) || own) write(file, display(view, own ? rate : null) + "\n");
            else if (file.exists() && !file.delete()) throw new Exception("cannot remove " + file.getName());
            return;
        }
        if (kind(row) == TEXTS) {
            write(new File(ramDir, TURNTO), "o".equals(value) ? "c\n" : "t\n");
            write(file, "g".equals(value) ? "1\n" : "0\n");
            return;
        }
        write(file, content(row, value) + "\n");
    }

    private static boolean valid(Object[] row, String value) {
        if (value == null) return false;
        if (kind(row) != CHOICE && kind(row) != VIEW && kind(row) != FPS && kind(row) != TEXTS) return "true".equals(value) || "false".equals(value);
        String[] all = choices((String) row[0]);
        for (int i = 0; i < all.length; i++) if (all[i].equals(value)) return true;
        return false;
    }

    /** At the start of the HMI: the saved values go back into the RAM files. Returns the number of values put back; never throws. */
    public static synchronized int restore() {
        int done = 0;
        boolean view = false;
        try {
            String text = forget(stored());
            int at = 0;
            while (at < text.length()) {
                int end = text.indexOf('\n', at);
                if (end < 0) end = text.length();
                String line = text.substring(at, end).trim();
                at = end + 1;
                int eq = line.indexOf('=');
                if (eq <= 0) continue;
                String id = line.substring(0, eq), value = line.substring(eq + 1);
                if ("settings.street_current".equals(id) && "true".equals(value)) { id = TEXT_ROW; value = "o"; }
                else if ("settings.full_text".equals(id) && "false".equals(value) && !"o".equals(effective(row(TEXT_ROW)))) { id = TEXT_ROW; value = "j"; }
                Object[] row = row(id);
                if (row == null || !valid(row, value)) continue;      // a row that is gone: its file is not written, the built in value counts
                try { apply(row, value); done++; if (MAP_VIEW.equals(id)) view = true; } catch (Throwable ignored) {}
            }
        } catch (Throwable ignored) {}
        // 0.5.2.18: without an own choice the map view is "Automatic". The receiver part takes "no file" as the view with cards, so the file is written here.
        if (!view) try { apply(row(MAP_VIEW), "auto"); } catch (Throwable ignored) {}
        return done;
    }

    String get(String id) { return id == null ? null : (String) draft.get(id); }

    void set(String id, String value) {
        Object[] row = row(id);
        if (row != null && valid(row, value)) { draft.put(id, value); error = null; }
    }

    boolean canEdit(String id) { return row(id) != null; }
    boolean busy() { return false; }
    boolean locked() { return false; }
    boolean aidChanged() { return false; }
    boolean savedAidChange() { return false; }
    String installedProfile() { return null; }
    String applyState() { return error == null ? IDLE : ERROR; }
    String error() { return error; }

    boolean isDirty() {
        for (int i = 0; i < TABLE.length; i++) {
            if (!draft.get(TABLE[i][0]).equals(installed.get(TABLE[i][0]))) return true;
        }
        return false;
    }

    /** 0.5.2.6: the row "Reset settings": every row of the draft goes back to the value this package starts with.
     *  Nothing is written before Save. */
    void defaults() {
        for (int i = 0; i < TABLE.length; i++) {
            String value = kind(TABLE[i]) == FPS ? RATE : (String) TABLE[i][5];
            if (valid(TABLE[i], value)) draft.put(TABLE[i][0], value);
        }
        error = null;
    }

    void discard() {
        for (int i = 0; i < TABLE.length; i++) draft.put(TABLE[i][0], installed.get(TABLE[i][0]));
        error = null;
    }

    /** true once after a Save that changed something the phone hears only when it connects. */
    boolean takeReconnect() { boolean now = reconnect; reconnect = false; return now; }

    private boolean changed(String[] ids) {
        for (int i = 0; i < ids.length; i++) if (!draft.get(ids[i]).equals(installed.get(ids[i]))) return true;
        return false;
    }

    /** Save: RAM files first (works at once), then the file that survives a restart. true: all of it worked. */
    boolean requestApply() {
        error = null;
        try {
            StringBuffer text = new StringBuffer();
            Object[] fps = row("settings.fps");
            String rateBefore = rate();
            for (int i = 0; i < TABLE.length; i++) {
                String id = (String) TABLE[i][0], value = (String) draft.get(id);
                if (value.equals(installed.get(id))) {      // not touched here: what counts now, the key may have changed it meanwhile
                    value = effective(TABLE[i]);
                    draft.put(id, value);
                    installed.put(id, value);
                } else apply(TABLE[i], value);
            }
            boolean again = changed(NEEDS_CONNECTION);
            /* beta.38: a rate the owner did not choose is not kept. It follows the cluster and the way of the picture, so a Save before the cluster was
             * recognised cannot pin the rate of the other cluster. The switch "picture directly" may have changed the rate in this very Save. */
            boolean ownRate = meaning(fps, head(ram(fps))) != null;
            if (!ownRate) {
                if (!rateBefore.equals(rate())) again = true;
                draft.put("settings.fps", rate());
            }
            if (again) reconnect = true;
            for (int i = 0; i < TABLE.length; i++) {
                String id = (String) TABLE[i][0];
                if (TABLE[i] == fps && !ownRate) continue;
                text.append(id).append('=').append(draft.get(id)).append('\n');
            }
            for (int i = 0; i < TABLE.length; i++) installed.put(TABLE[i][0], draft.get(TABLE[i][0]));
            try {
                write(new File(store), text.toString());
            } catch (Throwable problem) {
                error = "error.not_kept";       // works until the radio is switched off
                return false;
            }
            return true;
        } catch (Throwable problem) {
            error = "ui.apply_failed";
            return false;
        }
    }
}
