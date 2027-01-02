/* Part of the menu of this project, written for mst2d-carplay-aid (no part of https://github.com/tetesh/mst2-delphi-mod). It lives in this
 * folder because it is compiled together with files taken from there.
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

import de.vw.mib.datapool.LocalListItemControl;
import de.vw.mib.desktop.internal.DesktopManagerImpl;
import de.vw.mib.desktop.internal.ScreenAreaDude;
import de.vw.mib.desktop.internal.viewhandler.SmartViewHandler;
import de.vw.mib.graphics.Color;
import de.vw.mib.graphics.image.Image;
import de.vw.mib.list.ListItemControl;
import de.vw.mib.list.ListItemControlListener;
import de.vw.mib.viewmanager.internal.ViewHandler;
import de.vw.mib.widgets.controller.ButtonController;
import de.vw.mib.widgets.controller.WidgetController;
import de.vw.mib.widgets.event.OutEventListener;
import de.vw.mib.widgets.list.ListItemTransfer;
import de.vw.mib.widgets.models.AbstractTextModel;
import de.vw.mib.widgets.models.ButtonModel;
import de.vw.mib.widgets.models.ContainerModel;
import de.vw.mib.widgets.models.DropDownButtonModel;
import de.vw.mib.widgets.models.ListItemModel;
import de.vw.mib.widgets.models.StaticImageModel;
import de.vw.mib.widgets.models.TemplateListModel;
import de.vw.mib.widgets.models.ViewModel;
import de.vw.mib.widgets.models.WidgetModel;
import java.lang.reflect.Field;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Hashtable;
import java.util.Iterator;
import java.util.List;
import java.util.Map;

/** 0.5.2.15: the menu inside the radio's own App-Connect settings page, drawn with the radio's own rows.
 *
 * The page of the radio ("Ssm_5458") holds a row with a label, a value and an arrow that this radio keeps hidden (the choice of the
 * connection type). The list of the page makes as many copies of that row as the row's counter says and asks a "transfer" to fill each
 * copy. While the page is open we put our own counter and our own transfer on that one row. So every row of this menu is a row of the
 * radio: its frame, its font, its arrow, its tick pictures, its focus and its scrolling. Nothing is painted by us.
 *
 * On the radio's page there is one more row, "CarPlay settings". A press opens our pages in the same list: the rows of the radio are
 * hidden meanwhile, the title of the page shows ours, and the back arrow of the page goes one page back.
 *
 * Every change is remembered with the value of the radio and put back when the page is left, in the reverse order. If anything is not
 * as expected (no such row, the row is in use, a part is missing) nothing is touched and the page stays as the radio made it; the tile
 * in the main menu still opens the menu. The idea of using this very row comes from xPaiiN/mst2-carplay-vc (MIT), thank you; the code
 * here is written for this project.
 *
 * Main thread of the radio only (the refresh of the menu, twice a second, and the events of the widgets). */
final class StockPage {
    static final String VIEW = "Ssm_5458";
    private static final String LIST = ".Container.WidgetList", ROW = LIST + ".ConnectionType";
    private static final String[] LABELS = {".DropDownButton.TextLabel", ".DropDownButton.RowLabel", ".RowLabel", ".TextLabel"};
    private static final String VALUE = ".CurrentConnectiontype", SLOT = ".ArrowGlowContainer", ARROW = ".ArrowGlowContainer.Arrow";
    private static final String BOX = ".ScaleImage", BACK = ".ButtonClose 2", LINE = ".Separator";
    private static final String[] PRESS = {"buttonReleased", "released", "clicked"};
    private static final long PAIR_MS = 85L;
    private static final int INDENT = 18;

    private static final Count COUNT = new Count();
    private static final Map INDEX = new HashMap(), LISTENERS = new HashMap(), UNDO = new HashMap(), PLACE = new HashMap();
    private static final List UNDO_ORDER = new ArrayList(), HEADS = new ArrayList();
    private static final int[] BACK_IDS = {-1, -1, -1};
    private static final Events HEAD_BACK = new Events(null);

    /** what the page needs from the rest of the menu; the test gives its own */
    interface Host {
        /** runs the work on the main thread of the radio, right behind what is running now */
        void enqueue(Runnable work);
        /** the language of the radio, like de_DE */
        String locale();
        /** the values of the information page */
        Hashtable status();
    }

    private static Host host;
    private static StockMenu menu;
    private static Unit unit;
    private static ViewModel owner, refused;
    private static ListItemModel master;
    private static TemplateListModel list;
    private static StockMenu.Row[] rows = new StockMenu.Row[0];
    private static Image tickOn, tickOff;
    private static Color headColour;      // 0.5.3.2: the colour of the page title, for our headings
    private static Events rootEvents;
    private static WidgetController backController, rootController;
    private static boolean backTaken, giveBack, busy, lookSoon, heads;
    private static boolean placesHome, placesPage;      // 0.5.3.4: each record once per start of the radio
    private static String shownPage;

    private StockPage() {}

    // ---- the page of the radio comes and goes ----

    /** Twice a second from the refresh of the menu. */
    static void look(DesktopManagerImpl desktop, Host from) {
        try {
            host = from;
            ViewModel view = desktop.isSkinChanging() ? null : shown(desktop);
            if (view != owner && owner != null) left();
            if (view == null) {
                refused = null;
                if (Jump.running()) jump(desktop);
                return;
            }
            if (owner == null && view != refused) enter(view);
            if (owner != null) tick();
            if (Jump.running()) jump(desktop);
        } catch (RuntimeException error) {
            failed("STOCK_PAGE_FAILED", error);
        } catch (LinkageError error) {
            failed("STOCK_PAGE_FAILED", error);
        }
    }

    /** 0.5.3.24/25: the tile of the main menu asked for our menu (Jump): open our first page; on the overview press the radio's own button "Settings". */
    private static void jump(DesktopManagerImpl desktop) {
        try {
            int step = Jump.step(owner != null ? VIEW : desktop.getCurrentViewName(), owner != null && open() && menu.home() && rows.length > 0);
            if (step == Jump.PRESS) {
                ViewHandler handler = desktop.getCurrentViewHandler();
                WidgetModel part = handler == null || handler.getView() == null ? null : find(handler.getView(), Jump.BUTTON);
                WidgetController press = part == null || !part.is_visible() || !part.is_enabled() || !part.areParentsVisible() ? null : part.getController();
                if (press instanceof ButtonController) {
                    ((ButtonController) press).fire_released();      // what the button itself reports when a finger leaves it
                    mst2.eu.cluster.MenuBridge.event("tile: the button Settings of the App-Connect page was pressed for the driver");
                } else {
                    Jump.stop();
                    mst2.eu.cluster.MenuBridge.event("tile: the App-Connect page shows no button Settings, nothing more is done");
                }
            } else if (step == Jump.OPEN) {
                if (!busy && menu.tap(rows[0])) refresh();
                mst2.eu.cluster.MenuBridge.event("tile: our menu is open in the App-Connect settings");
            } else if (step == Jump.END) {
                mst2.eu.cluster.MenuBridge.event("tile: the way to the App-Connect settings was not finished in time");
            }
        } catch (RuntimeException error) {
            Jump.stop();
            MenuDiagnostics.failure("TILE_JUMP_FAILED", error);
        } catch (LinkageError error) {
            Jump.stop();
            MenuDiagnostics.failure("TILE_JUMP_FAILED", error);
        }
    }

    /** The menu bundle stops: the page of the radio gets everything back. */
    static void retire() {
        try {
            left();
        } catch (RuntimeException error) {
            MenuDiagnostics.failure("STOCK_PAGE_LEAVE_FAILED", error);
        } catch (LinkageError error) {
            MenuDiagnostics.failure("STOCK_PAGE_LEAVE_FAILED", error);
        }
    }

    private static void failed(String event, Throwable error) {
        MenuDiagnostics.failure(event, error);
        ViewModel view = owner;
        try {
            left();
        } catch (RuntimeException ignored) {
        } catch (LinkageError ignored) {
        }
        refused = view;      // not again on this page until it was left once
    }

    private static ViewModel shown(DesktopManagerImpl desktop) {
        ViewHandler handler = null;
        if (VIEW.equals(desktop.getCurrentViewName())) {
            handler = desktop.getCurrentViewHandler();
        } else {
            try {      // after voice control was used once the radio answers with an empty name (see MenuView)
                Field field = DesktopManagerImpl.class.getDeclaredField("screenAreaDudes");
                field.setAccessible(true);
                Map layers = (Map) field.get(desktop);
                for (Iterator i = layers == null ? null : layers.values().iterator(); i != null && handler == null && i.hasNext();) {
                    ScreenAreaDude layer = (ScreenAreaDude) i.next();
                    if (layer == null || !VIEW.equals(layer.getCurrentViewName())) continue;
                    SmartViewHandler smart = layer.getCurrentViewHandler();
                    handler = smart == null ? null : smart.getViewHandler();
                }
            } catch (NoSuchFieldException ignored) {
            } catch (IllegalAccessException ignored) {
            }
        }
        return handler == null ? null : handler.getView();
    }

    private static void enter(ViewModel view) {
        WidgetModel row = find(view, ROW), rowList = find(view, LIST);
        if (!(row instanceof ListItemModel) || !(rowList instanceof TemplateListModel) || label(row) == null || text(row, VALUE) == null) {
            refused = view;
            MenuDiagnostics.log("STOCK_PAGE_OFF", "the row of the radio is not there");
            return;
        }
        if (row.is_visible()) {      // this radio uses the row itself: hands off
            refused = view;
            MenuDiagnostics.log("STOCK_PAGE_OFF", "the row of the radio is in use");
            return;
        }
        owner = view;
        master = (ListItemModel) row;
        list = (TemplateListModel) rowList;
        unit = new Unit(MenuCatalog.language(null, host.locale()));
        menu = new StockMenu(unit);
        menu.open();
        ticks(view);
        heads(view);
        hookBack(view);
        hookRoot(view);
        shownPage = null;
        COUNT.count = 0;
        final ListItemControl stockControl = master.getListItemControl();
        final ListItemTransfer stockTransfer = list.getListItemTransfer();
        final int limit = master.get_limitation();
        final ListItemModel m = master;
        final TemplateListModel l = list;
        undo("control", master, new Runnable() {
            public void run() {
                m.setListItemControl(stockControl);
                m.set_limitation(limit);
                if (l.getListItemTransfer() instanceof Transfer) l.setListItemTransfer(stockTransfer);
            }
        });
        if (limit >= 0) master.set_limitation(-1);
        master.setListItemControl(COUNT);
        list.setListItemTransfer(new Transfer(stockTransfer instanceof Transfer ? ((Transfer) stockTransfer).stock : stockTransfer));
        visible(master, true);
        refresh();
        MenuDiagnostics.log("STOCK_PAGE_ON", tickOn == null ? "no tick pictures, words instead" : "with tick pictures");
    }

    private static void left() {
        if (owner == null && UNDO.isEmpty()) return;
        try {
            releaseBack();
            if (backController != null) backController.removeOutEventListener(HEAD_BACK);
            if (rootController != null && rootEvents != null) rootController.removeOutEventListener(rootEvents);
        } catch (RuntimeException error) {
            backTaken = false;
            MenuDiagnostics.failure("STOCK_PAGE_BACK_FAILED", error);
        }
        for (int i = UNDO_ORDER.size() - 1; i >= 0; i--) {
            try {
                ((Runnable) UNDO.get(UNDO_ORDER.get(i))).run();
            } catch (RuntimeException error) {
                MenuDiagnostics.failure("STOCK_PAGE_UNDO_FAILED", error);
            } catch (LinkageError error) {
                MenuDiagnostics.failure("STOCK_PAGE_UNDO_FAILED", error);
            }
        }
        UNDO.clear();
        UNDO_ORDER.clear();
        INDEX.clear();
        LISTENERS.clear();
        PLACE.clear();
        HEADS.clear();
        HEAD_BACK.reset();
        backController = rootController = null;
        rootEvents = null;
        master = null;
        list = null;
        owner = null;
        menu = null;
        unit = null;
        tickOn = tickOff = null;
        headColour = null;
        giveBack = lookSoon = busy = false;
        rows = new StockMenu.Row[0];
    }

    private static boolean open() { return master != null && menu != null; }

    // ---- drawing ----

    private static void refresh() {
        if (!open()) return;
        boolean sub = !menu.home();
        if (sub) takeBack();
        else giveBack = backTaken;      // the press that led here still fires: the radio gets its arrow back at the next look
        unit.fresh();
        rows = menu.rows();
        heads = false;
        for (int i = 0; i < rows.length; i++) heads |= rows[i].style == StockMenu.HEAD;
        visible(master, true);
        WidgetModel[] stock = list.getChildren();
        for (int i = 0; stock != null && i < stock.length; i++) {
            if (stock[i] == master || !(stock[i] instanceof ListItemModel) || ends(stock[i], ROW)) continue;
            if (sub) {
                if (stock[i].is_visible()) visible(stock[i], false);
            } else {
                restore("visible", stock[i]);      // only what we hid comes back
                List clones = ((ListItemModel) stock[i]).getItemClones();
                for (int k = 0; clones != null && k < clones.size(); k++) restore("visible", clones.get(k));
            }
        }
        INDEX.clear();
        COUNT.set(rows.length);
        COUNT.refresh();
        if (shownPage == null || !shownPage.equals(menu.page())) {
            shownPage = menu.page();
            list.setFocusedIndex(-1);
            list.resetListView();
        }
        String title = menu.title();
        for (int i = 0; i < HEADS.size(); i++) {
            Object[] head = (Object[]) HEADS.get(i);
            write((AbstractTextModel) head[0], title == null ? (String) head[1] : title);
        }
    }

    /** Twice a second while the page is open: values that changed meanwhile, and parts the radio moved after our drawing. */
    private static void tick() {
        if (!open()) return;
        if (giveBack && menu.home()) {
            giveBack = false;
            releaseBack();
        }
        unit.fresh();
        StockMenu.Row[] now = menu.rows();
        boolean same = now.length == rows.length;
        for (int i = 0; same && i < now.length; i++) same = now[i].same(rows[i]);
        if (same) align();
        else refresh();
    }

    private static void align() {
        Object[] items = INDEX.keySet().toArray();
        for (int i = 0; i < items.length; i++) {
            Integer n = (Integer) INDEX.get(items[i]);
            if (n != null && n.intValue() < rows.length) paint((ListItemModel) items[i], rows[n.intValue()]);
        }
    }

    /** Right behind a drawing the radio sets the parts of a new row once more: look again as soon as it is done. */
    private static void lookSoon() {
        if (lookSoon) return;
        lookSoon = true;
        final ViewModel mine = owner;
        host.enqueue(new Runnable() {
            public void run() {
                lookSoon = false;
                try {
                    if (owner == mine && open()) {
                        align();
                        boolean home = menu.home();
                        if (home ? !placesHome : !placesPage) {
                            if (home) placesHome = true;
                            else placesPage = true;
                            places(home ? "home" : "page");
                        }
                    }
                } catch (RuntimeException error) {
                    failed("STOCK_PAGE_ALIGN_FAILED", error);
                } catch (LinkageError error) {
                    failed("STOCK_PAGE_ALIGN_FAILED", error);
                }
            }
        });
    }

    /** 0.5.3.4, debug record: where the radio put the rows of the page and the parts of our first rows. Names of the radio and numbers only (x,y,width,height). */
    private static void places(String which) {
        StringBuffer t = new StringBuffer(which);
        box(t.append(" list "), list);
        WidgetModel[] stock = list.getChildren();
        for (int i = 0; stock != null && i < stock.length && i < 12; i++) {
            if (stock[i] == null) continue;
            t.append(" | ").append(ViewSurvey.safe(stock[i].get_name())).append(stock[i].is_visible() ? " shown " : " hidden ");
            box(t, stock[i]);
        }
        List clones = master.getItemClones();
        for (int i = 0; clones != null && i < clones.size() && i < 2; i++) {
            if (!(clones.get(i) instanceof WidgetModel)) continue;
            WidgetModel item = (WidgetModel) clones.get(i);
            box(t.append(" | copy ").append(i).append(' '), item);
            parts(t, item, 0);
        }
        MenuDiagnostics.log("STOCK_PAGE_PLACES", t.toString());
    }

    private static void box(StringBuffer t, WidgetModel w) {
        t.append(w.get_x()).append(',').append(w.get_y()).append(',').append(w.get_width()).append(',').append(w.get_height());
    }

    private static void parts(StringBuffer t, WidgetModel w, int depth) {
        WidgetModel[] children = w instanceof ContainerModel && depth < 4 ? ((ContainerModel) w).getChildren() : null;
        for (int i = 0; children != null && i < children.length && i < 10; i++) {
            if (children[i] == null) continue;
            t.append(" ; ").append(depth).append(':').append(ViewSurvey.safe(children[i].get_name())).append(children[i].is_visible() ? " " : " hidden ");
            box(t, children[i]);
            parts(t, children[i], depth + 1);
        }
    }

    private static void draw(ListItemModel item, int index) {
        if (index < 0 || index >= rows.length) return;
        INDEX.put(item, new Integer(index));
        listen(item);
        paint(item, rows[index]);
        lookSoon();
    }

    private static void paint(ListItemModel item, StockMenu.Row row) {
        final AbstractTextModel label = label(item);
        AbstractTextModel value = text(item, VALUE);
        WidgetModel arrow = find(item, ARROW);
        final DropDownButtonModel press = pressPart(item);
        if (press != null && press.is_openDropDown()) {      // the list of the radio behind this row is not ours to open
            undo("open", press, new Runnable() {
                public void run() { press.set_openDropDown(true); }
            });
            press.set_openDropDown(false);
        }
        keepText(label);
        keepText(value);
        write(label, row.text);
        boolean ticked = row.style == StockMenu.SWITCH || row.style == StockMenu.PICK;
        Image tick = ticked ? (row.on ? tickOn : tickOff) : null;
        String right = !ticked ? row.value : tick != null ? "" : unit.text(row.style == StockMenu.PICK ? (row.on ? "ui.selected" : "") : row.on ? "ui.on" : "ui.off");
        write(value, right);
        show(value, right.length() > 0);
        // 0.5.3.1: nothing stands on the right (a switch, a further page, a heading): the name may use that room too, and no line parts the row
        boolean wide = right.length() == 0;
        show(find(item, LINE), !wide);
        show(find(item, BOX), row.style >= StockMenu.GO);
        picture(press, arrow, tick);
        // 0.5.3.3: the arrow of the radio's row says "a list of values"; a row that leads to a further page is a plain button, as in the radio's own menus
        show(find(item, SLOT), tick != null || row.style == StockMenu.CHOICE);
        boolean locked = row.locked();
        // 0.5.3.2: a heading has no frame behind it, so the colour of a row's name is lost on the page; it takes the colour of the page title
        colour(label, locked ? Color.GRAY : row.style == StockMenu.HEAD ? headColour : null);
        colour(value, locked ? Color.GRAY : null);
        if (press != null && press.is_enabled() == locked) {
            final boolean was = press.is_enabled();
            undo("enabled", press, new Runnable() {
                public void run() { press.set_enabled(was); }
            });
            press.set_enabled(!locked);
        }
        final boolean selectable = item.is_selectable();
        final ListItemModel it = item;
        undo("selectable", item, new Runnable() {
            public void run() { it.set_selectable(selectable); }
        });
        if (item.is_selectable() != row.selectable()) item.set_selectable(row.selectable());
        // on a page with headings the rows stand a little to the right of them, as on the settings pages of the radio
        if (label != null) {
            int[] at = (int[]) PLACE.get(label);
            if (at == null) {
                at = new int[] {label.get_x(), label.get_width()};
                PLACE.put(label, at);
                final int[] stock = at;
                undo("place", label, new Runnable() {
                    public void run() {
                        label.set_x(stock[0]);
                        label.set_width(stock[1]);
                    }
                });
            }
            int shift = heads && row.style != StockMenu.HEAD && at[1] > 4 * INDENT ? INDENT : 0;
            int more = wide ? room(item, label, at, value) : 0;
            if (label.get_x() != at[0] + shift) label.set_x(at[0] + shift);
            if (label.get_width() != at[1] - shift + more) label.set_width(at[1] - shift + more);
        }
    }

    /** How far the name may reach to the right: up to the right edge of the value of the radio's row. 0 when the places cannot be compared. */
    private static int room(WidgetModel item, WidgetModel label, int[] stock, WidgetModel value) {
        if (value == null) return 0;
        int left = origin(item, label), right = origin(item, value);
        if (left == Integer.MIN_VALUE || right == Integer.MIN_VALUE) return 0;
        int more = (right + value.get_x() + value.get_width()) - (left + stock[0] + stock[1]);
        return more > 0 ? more : 0;
    }

    /** Where the box a part stands in begins, measured from the row. */
    private static int origin(WidgetModel item, WidgetModel part) {
        int x = 0;
        WidgetModel up = part.getParent();
        for (int i = 0; i < 8 && up != null; i++) {
            if (up == item) return x;
            x += up.get_x();
            up = up.getParent();
        }
        return Integer.MIN_VALUE;
    }

    private static void colour(final AbstractTextModel text, Color wanted) {
        if (text == null) return;
        if (wanted == null) {
            restore("colour", text);
            return;
        }
        final Color was = text.get_colorForeground();
        undo("colour", text, new Runnable() {
            public void run() {
                if (text.get_colorForeground() != was) text.set_colorForeground(was);
            }
        });
        if (text.get_colorForeground() != wanted) text.set_colorForeground(wanted);
    }

    /** The tick of a switch stands where the arrow of the row stands; the button would else paint its own pictures over it. */
    private static void picture(final ButtonModel press, WidgetModel slot, Image tick) {
        if (!(slot instanceof StaticImageModel)) return;
        final StaticImageModel p = (StaticImageModel) slot;
        if (tick == null) {
            restore("states", press);
            restore("image", p);
            return;
        }
        final Image was = p.get_image();
        undo("image", p, new Runnable() {
            public void run() { p.set_image(was); }
        });
        final Image[] states = press == null ? null : press.get_imagesState();
        if (states != null && states.length > 0) {
            undo("states", press, new Runnable() {
                public void run() { press.set_imagesState(states); }
            });
            Image[] now = press.get_imagesState();
            if (now == null || now.length == 0 || now[0] != tick) {
                Image[] all = new Image[states.length];
                for (int i = 0; i < all.length; i++) all[i] = tick;
                press.set_imagesState(all);
            }
        }
        if (p.get_image() != tick) p.set_image(tick);
    }

    /** The two pictures of a tick box, taken from a row of the radio's page that has one. None found: the state stands there in words. */
    private static void ticks(ViewModel view) {
        WidgetModel[] stock = ((ContainerModel) find(view, LIST)).getChildren();
        for (int i = 0; tickOn == null && stock != null && i < stock.length; i++) {
            if (!(stock[i] instanceof ListItemModel) || ends(stock[i], ROW)) continue;
            ButtonModel box = button(stock[i], 0);
            if (box == null || box instanceof DropDownButtonModel) continue;
            Image[] states = box.get_imagesState();
            if (states != null && states.length >= 2 && states[0] != null && states[1] != null && states[0] != states[1]) {
                tickOff = states[0];
                tickOn = states[1];
            }
        }
    }

    private static void heads(ViewModel view) {
        List found = new ArrayList();
        collect(view, ".TextLabel", found, 0);
        collect(view, ".SEAT_Label", found, 0);
        for (int i = 0; i < found.size(); i++) {
            WidgetModel w = (WidgetModel) found.get(i);
            String name = w.getQualifiedName();
            if (!(w instanceof AbstractTextModel) || name == null || name.indexOf("headline") < 0 || name.indexOf("ButtonClose") >= 0) continue;
            AbstractTextModel head = (AbstractTextModel) w;
            HEADS.add(new Object[] {head, head.get_text()});
            if (headColour == null) headColour = head.get_colorForeground();
            keepText(head);
        }
    }

    // ---- the back arrow of the page ----

    private static void hookBack(ViewModel view) {
        WidgetModel arrow = find(view, BACK);
        WidgetController c = arrow instanceof ButtonModel ? arrow.getController() : null;
        if (c != null) {
            c.removeOutEventListener(HEAD_BACK);
            c.addOutEventListener(HEAD_BACK);
            backController = c;
        }
    }

    private static void hookRoot(ViewModel view) {
        rootController = view.getController();
        rootEvents = new Events(null);
        if (rootController != null) rootController.addOutEventListener(rootEvents);
    }

    /** On our pages the arrow goes one page back: its own events are off meanwhile. */
    private static void takeBack() {
        if (backController == null || backTaken) return;
        for (int i = 0; i < PRESS.length; i++) {
            int id = backController.getOutEventMapping(PRESS[i]);
            if (id != -1) {
                BACK_IDS[i] = id;
                backTaken = true;
                backController.setOutEventMapping(PRESS[i], -1);
            }
        }
    }

    private static void releaseBack() {
        if (backTaken && backController != null) {
            for (int i = 0; i < PRESS.length; i++) {
                if (BACK_IDS[i] != -1 && backController.getOutEventMapping(PRESS[i]) == -1) backController.setOutEventMapping(PRESS[i], BACK_IDS[i]);
            }
        }
        for (int i = 0; i < BACK_IDS.length; i++) BACK_IDS[i] = -1;
        backTaken = false;
    }

    // ---- presses ----

    private static final class Events implements OutEventListener {
        final ListItemModel row;
        private boolean pressed;
        private long released;

        Events(ListItemModel row) { this.row = row; }

        void reset() { pressed = false; released = 0L; }

        /** One press fires several events; only one of them counts. */
        boolean accept(String name) {
            if ("pressed".equals(name) || "buttonPressed".equals(name)) {
                pressed = true;
                return false;
            }
            if (!"released".equals(name) && !"buttonReleased".equals(name)) return false;
            long now = System.currentTimeMillis();
            if (!pressed && now >= released && now - released < PAIR_MS) return false;
            pressed = false;
            released = now;
            return true;
        }

        public void outHMIEventFired(String s) { event(this, s); }
        public void outListItemEventFired(String s, int i, int j, int k, int l, String s1, long i1) { event(this, s); }
        public void outIntegerEventFired(String s, int i) {}
        public void outBooleanEventFired(String s, boolean flag) {}
        public void outStringEventFired(String s, String s1) {}
        public void outPointEventFired(String s, int i, int j, int k, int l) {}
        public void outSpellerEventFired(String s, String s1, int i, int j, int k) {}
    }

    private static void event(Events from, String s) {
        try {
            if (from == rootEvents) {
                if ("ViewLeft".equals(s)) left();
                return;
            }
            if (!open() || busy || (from != HEAD_BACK && LISTENERS.get(from.row) != from)) return;
            if (from.row != null) lookSoon();      // the radio paints the texts of a row again on every touch
            if (!from.accept(s)) return;
            busy = true;
            try {
                boolean changed;
                if (from == HEAD_BACK) {
                    changed = backTaken && menu.back();
                } else {
                    Integer index = (Integer) INDEX.get(from.row);
                    changed = index != null && index.intValue() < rows.length && menu.tap(rows[index.intValue()]);
                }
                if (changed) refresh();
            } finally {
                busy = false;
            }
        } catch (RuntimeException error) {
            failed("STOCK_PAGE_EVENT_FAILED", error);
        } catch (LinkageError error) {
            failed("STOCK_PAGE_EVENT_FAILED", error);
        }
    }

    private static void listen(ListItemModel item) {
        Events events = (Events) LISTENERS.get(item);
        if (events == null) {
            events = new Events(item);
            LISTENERS.put(item, events);
        }
        attach(item, events, 0);
    }

    private static void attach(final WidgetModel w, final Events events, int depth) {
        if (w == null || depth > 3) return;
        final WidgetController c = w.getController();
        if (c != null) {
            c.removeOutEventListener(events);
            c.addOutEventListener(events);
            undo("listener", w, new Runnable() {
                public void run() { c.removeOutEventListener(events); }
            });
        }
        WidgetModel[] children = w instanceof ContainerModel ? ((ContainerModel) w).getChildren() : null;
        for (int i = 0; children != null && i < children.length; i++) attach(children[i], events, depth + 1);
    }

    // ---- the counter and the filler of the row ----

    private static final class Count extends LocalListItemControl {
        private final List heard = new ArrayList();
        int count;

        Count() { super(0); }

        public int getItemCount() { return count; }

        public void addListItemControlListener(ListItemControlListener listener) {
            super.addListItemControlListener(listener);
            heard.add(listener);
        }

        public void removeListItemControlListener(ListItemControlListener listener) {
            super.removeListItemControlListener(listener);
            heard.remove(listener);
        }

        /** The list keeps its own copy of the number and takes a new one only when told. */
        void set(int n) {
            if (count == n) return;
            count = n;
            Object[] all = heard.toArray();
            for (int i = 0; i < all.length; i++) ((ListItemControlListener) all[i]).listChanged(n);
        }
    }

    private static final class Transfer implements ListItemTransfer {
        final ListItemTransfer stock;

        Transfer(ListItemTransfer stock) { this.stock = stock; }

        public boolean transferData(ListItemModel item, int i, int j) {
            boolean result = stock == null || stock.transferData(item, i, j);
            try {
                if (open() && list.getListItemTransfer() == this && ends(item, ROW)) draw(item, j);
            } catch (RuntimeException error) {
                MenuDiagnostics.failure("STOCK_PAGE_ROW_FAILED", error);
            } catch (LinkageError error) {
                MenuDiagnostics.failure("STOCK_PAGE_ROW_FAILED", error);
            }
            return result;
        }
    }

    // ---- what was changed, to put it back ----

    private static String key(String what, Object widget) { return what + "@" + System.identityHashCode(widget); }

    /** The first value counts: it is the one of the radio. */
    private static void undo(String what, Object widget, Runnable back) {
        String key = key(what, widget);
        if (!UNDO.containsKey(key)) {
            UNDO.put(key, back);
            UNDO_ORDER.add(key);
        }
    }

    private static void restore(String what, Object widget) {
        Runnable back = widget == null ? null : (Runnable) UNDO.get(key(what, widget));
        if (back != null) back.run();
    }

    private static void keepText(final AbstractTextModel w) {
        if (w == null || UNDO.containsKey(key("text", w))) return;
        final String stock = w.get_text();
        undo("text", w, new Runnable() {
            public void run() { write(w, stock); }
        });
    }

    private static void show(final WidgetModel w, boolean flag) {
        if (w == null || w.is_visible() == flag) return;
        final boolean was = w.is_visible();
        undo("visible", w, new Runnable() {
            public void run() { w.set_visible(was); }
        });
        w.set_visible(flag);
    }

    /** The list takes a row only while its pattern is visible; the copies carry their own flag. */
    private static void visible(WidgetModel row, boolean flag) {
        show(row, flag);
        List clones = row instanceof ListItemModel ? ((ListItemModel) row).getItemClones() : null;
        for (int i = 0; clones != null && i < clones.size(); i++) {
            if (clones.get(i) instanceof WidgetModel) show((WidgetModel) clones.get(i), flag);
        }
    }

    // ---- finding parts by the names the maker of the radio gave them ----

    private static boolean ends(WidgetModel w, String suffix) {
        String name = w == null ? null : w.getQualifiedName();
        return name != null && name.endsWith(suffix);
    }

    private static void collect(WidgetModel w, String suffix, List found, int depth) {
        if (w == null || depth > 12) return;
        if (ends(w, suffix)) found.add(w);
        WidgetModel[] children = w instanceof ContainerModel ? ((ContainerModel) w).getChildren() : null;
        for (int i = 0; children != null && i < children.length; i++) collect(children[i], suffix, found, depth + 1);
    }

    private static WidgetModel find(WidgetModel root, String suffix) {
        List found = new ArrayList();
        collect(root, suffix, found, 0);
        return found.isEmpty() ? null : (WidgetModel) found.get(0);
    }

    private static AbstractTextModel text(WidgetModel row, String suffix) {
        WidgetModel w = find(row, suffix);
        return w instanceof AbstractTextModel ? (AbstractTextModel) w : null;
    }

    private static AbstractTextModel label(WidgetModel row) {
        for (int i = 0; i < LABELS.length; i++) {
            AbstractTextModel found = text(row, LABELS[i]);
            if (found != null && !ends(found, VALUE)) return found;
        }
        return null;
    }

    private static void write(AbstractTextModel w, String s) {
        if (w != null && s != null && !s.equals(w.get_text())) w.set_text(s);
    }

    private static DropDownButtonModel pressPart(WidgetModel w) {
        ButtonModel b = button(w, 0);
        return b instanceof DropDownButtonModel ? (DropDownButtonModel) b : null;
    }

    private static ButtonModel button(WidgetModel w, int depth) {
        if (w instanceof ButtonModel) return (ButtonModel) w;
        WidgetModel[] children = w instanceof ContainerModel && depth < 6 ? ((ContainerModel) w).getChildren() : null;
        for (int i = 0; children != null && i < children.length; i++) {
            ButtonModel b = button(children[i], depth + 1);
            if (b != null) return b;
        }
        return null;
    }

    // ---- the settings behind the rows: a choice counts at once ----

    private static final class Unit implements StockMenu.Env {
        private final String language;
        private final MenuSettings settings = MenuSettings.open(null);
        private Hashtable info;

        Unit(String language) { this.language = language; }

        /** the values of the information page are read once per drawing */
        void fresh() { info = null; }

        public String get(String id) { return settings.get(id); }

        public boolean editable(String id) { return settings.canEdit(id); }

        public boolean set(String id, String value) {
            if (!settings.canEdit(id)) return false;
            settings.set(id, value);
            return save();
        }

        public boolean reset() {
            settings.defaults();
            return save();
        }

        public void zoom(int steps) { mst2.eu.cluster.MenuBridge.zoom(steps); }

        private boolean save() {
            boolean saved = settings.requestApply();
            if (settings.takeReconnect()) mst2.eu.cluster.MenuBridge.reconnect();
            if (!saved) MenuDiagnostics.log("STOCK_PAGE_SAVE_FAILED", String.valueOf(settings.error()));
            return saved;
        }

        public String info(String id) {
            if (info == null) info = host == null ? null : host.status();
            if (info == null) info = new Hashtable();
            Object value = info.get(id);
            if (value == null) return null;
            String key = id + "." + value.toString().toLowerCase(java.util.Locale.ENGLISH), translated = MenuCatalog.text(key, language);
            return key.equals(translated) ? value.toString() : translated;
        }

        public String text(String key) { return key == null || key.length() == 0 ? "" : MenuCatalog.text(key, language); }
    }
}
