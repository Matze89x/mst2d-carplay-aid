/* Part of the menu of this project, written for mst2d-carplay-aid (no part of https://github.com/tetesh/mst2-delphi-mod). It lives in this
 * folder because it is compiled together with files taken from there.
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

import de.vw.mib.desktop.internal.DesktopManagerImpl;
import de.vw.mib.desktop.internal.ScreenAreaDude;
import de.vw.mib.desktop.internal.viewhandler.SmartViewHandler;
import de.vw.mib.viewmanager.internal.ViewHandler;
import java.lang.reflect.Field;
import java.util.Iterator;
import java.util.Map;

/** The main menu of the radio, also when another layer of the screen lies above it.
 *
 * The radio keeps one record per screen layer (menu, stage, voice control, popup, parking ...). getCurrentViewName() gives the name of the
 * highest layer that has a record, and a layer that was used once keeps its record with the name "" for the rest of the drive. After the
 * first use of voice control the answer is therefore "" and never again "Sgm", and the entry in the main menu stayed away until the next
 * start of the radio. Here the record that holds the main menu is asked itself. Nothing of the radio is changed. */
final class MenuView {
    final String name;
    final ViewHandler handler;
    private static boolean told;

    private MenuView(String name, ViewHandler handler) {
        this.name = name;
        this.handler = handler;
    }

    private static boolean mainMenu(String name) {
        return "Sgm".equals(name) || "Fd".equals(name) || "Fds".equals(name);
    }

    /** null: the main menu is not on the screen. Main thread of the radio only. */
    static MenuView find(DesktopManagerImpl desktop) {
        String name = desktop.getCurrentViewName();
        if (mainMenu(name)) {
            ViewHandler handler = desktop.getCurrentViewHandler();
            return handler == null ? null : new MenuView(name, handler);
        }
        try {
            Field field = DesktopManagerImpl.class.getDeclaredField("screenAreaDudes");
            field.setAccessible(true);
            Map layers = (Map) field.get(desktop);
            if (layers == null) return null;
            for (Iterator i = layers.values().iterator(); i.hasNext();) {
                ScreenAreaDude layer = (ScreenAreaDude) i.next();
                String shown = layer == null ? null : layer.getCurrentViewName();
                if (!mainMenu(shown)) continue;
                SmartViewHandler smart = layer.getCurrentViewHandler();
                ViewHandler handler = smart == null ? null : smart.getViewHandler();
                if (handler == null) continue;
                if (!told) {
                    told = true;
                    MenuDiagnostics.log("MENU_UNDER_LAYER", "above it: '" + name + "'");
                }
                return new MenuView(shown, handler);
            }
        } catch (Exception error) {
            MenuDiagnostics.failure("LAYERS_FAILED", error);
        }
        return null;
    }
}
