/* Part of the menu of this project, written for mst2d-carplay-aid (no part of https://github.com/tetesh/mst2-delphi-mod). It lives in this
 * folder because it is compiled together with files taken from there.
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

import de.vw.mib.desktop.internal.DesktopManagerImpl;
import de.vw.mib.desktop.internal.ScreenAreaDude;
import de.vw.mib.desktop.internal.viewhandler.SmartViewHandler;
import de.vw.mib.viewmanager.internal.ViewHandler;
import de.vw.mib.widgets.models.ContainerModel;
import de.vw.mib.widgets.models.TemplateListModel;
import de.vw.mib.widgets.models.WidgetModel;
import java.lang.reflect.Field;
import java.util.HashSet;
import java.util.Iterator;
import java.util.Map;

/** 0.5.2.7, only with the debug file on the card: which screens of the radio were opened and which lists they hold.
 *
 * The entry of this menu is to move into the App-Connect settings of the radio. For that we must know what that screen is called while it
 * is shown and whether it is built from a list with row templates like the main menu; the firmware alone does not say it for sure. Each
 * screen is written once per start: its short name and, per list, the design names and kinds of the rows. These are names the maker of
 * the radio gave its parts. No text of the screen is read, so nothing the driver sees or typed gets into the record. Nothing of the
 * radio is changed. Without the debug file this class does nothing. */
final class ViewSurvey {
    static final int MAX_VIEWS = 40, MAX_LISTS = 6, MAX_ROWS = 8, MAX_DEPTH = 12;
    private static final HashSet seen = new HashSet();
    private static String last;

    private ViewSurvey() {}

    /** Main thread of the radio only (the menu's refresh, twice a second). */
    static void look(DesktopManagerImpl desktop) {
        try {
            if (!mst2.eu.cluster.MenuBridge.debug()) return;
            String name = desktop.getCurrentViewName();
            if (fresh(name)) {
                ViewHandler handler = desktop.getCurrentViewHandler();
                MenuDiagnostics.log("VIEW", line(name, handler == null ? null : handler.getView()));
            }
            // After voice control was used once the radio answers with an empty name (see MenuView): every layer is asked itself.
            Field field = DesktopManagerImpl.class.getDeclaredField("screenAreaDudes");
            field.setAccessible(true);
            Map layers = (Map) field.get(desktop);
            if (layers == null) return;
            for (Iterator i = layers.values().iterator(); i.hasNext();) {
                ScreenAreaDude layer = (ScreenAreaDude) i.next();
                String shown = layer == null ? null : layer.getCurrentViewName();
                if (!fresh(shown)) continue;
                SmartViewHandler smart = layer.getCurrentViewHandler();
                ViewHandler handler = smart == null ? null : smart.getViewHandler();
                MenuDiagnostics.log("VIEW", line(shown, handler == null ? null : handler.getView()));
            }
        } catch (NoSuchFieldException error) {
            MenuDiagnostics.failure("VIEW_SURVEY_FAILED", error);
        } catch (IllegalAccessException error) {
            MenuDiagnostics.failure("VIEW_SURVEY_FAILED", error);
        } catch (RuntimeException error) {
            MenuDiagnostics.failure("VIEW_SURVEY_FAILED", error);
        } catch (LinkageError error) {
            MenuDiagnostics.failure("VIEW_SURVEY_FAILED", error);
        }
    }

    /** true: this screen was not written yet in this start (and the record is not full). */
    static synchronized boolean fresh(String name) {
        if (name == null || name.length() == 0 || name.equals(last)) return false;
        if (seen.contains(name)) { last = name; return false; }
        if (seen.size() >= MAX_VIEWS) return false;
        last = name;
        return seen.add(name);
    }

    static String line(String name, WidgetModel root) {
        StringBuffer text = new StringBuffer(safe(name));
        if (root == null) return text.append(" no view").toString();
        int[] lists = {0};
        lists(root, text, lists, 0);
        if (lists[0] == 0) text.append(" no list");
        return text.toString();
    }

    private static void lists(WidgetModel widget, StringBuffer text, int[] lists, int depth) {
        if (widget == null || depth > MAX_DEPTH || lists[0] >= MAX_LISTS) return;
        WidgetModel[] children = widget instanceof ContainerModel ? ((ContainerModel) widget).getChildren() : null;
        if (widget instanceof TemplateListModel) {
            TemplateListModel list = (TemplateListModel) widget;
            lists[0]++;
            text.append(" | list ").append(safe(widget.get_name())).append(' ').append(kind(widget))
                    .append(" items=").append(list.get_itemCount()).append(list.isDynamic() ? " dynamic" : " fixed").append(" rows:");
            for (int i = 0; children != null && i < children.length && i < MAX_ROWS; i++) {
                if (children[i] != null) text.append(' ').append(safe(children[i].get_name())).append('/').append(kind(children[i]));
            }
            if (children != null && children.length > MAX_ROWS) text.append(" +").append(children.length - MAX_ROWS);
            return;                                    // the rows of a list are its templates: no deeper
        }
        for (int i = 0; children != null && i < children.length; i++) lists(children[i], text, lists, depth + 1);
    }

    private static String kind(Object widget) {
        String name = widget.getClass().getName();
        return name.substring(name.lastIndexOf('.') + 1);
    }

    /** Design names are short words; anything else (length, odd signs) is cut so that no free text can get into the record. */
    static String safe(String name) {
        if (name == null) return "-";
        StringBuffer out = new StringBuffer();
        for (int i = 0; i < name.length() && out.length() < 32; i++) {
            char c = name.charAt(i);
            out.append(c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c >= '0' && c <= '9' || c == '_' || c == '-' ? c : c == ' ' ? '_' : '?');
        }
        return out.length() == 0 ? "-" : out.toString();
    }
}
