/* Part of the menu of this project, written for mst2d-carplay-aid. It lives in this folder because it is compiled together with files taken from
 * https://github.com/tetesh/mst2-delphi-mod and takes the place of a file of the same name there (same interface, own content).
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

import java.util.HashSet;

final class MenuDiagnostics {
    private static final HashSet loggedFailures = new HashSet();

    private MenuDiagnostics() {}

    static void log(String event) {
        log(event, null);
    }

    static void log(String event, String detail) {
        // quiet events of every page change are not written; the first attach and all failures are
        if ("PAGE_OPEN".equals(event) || "PAGE_CLOSE".equals(event) || "ENTRY_FONT".equals(event)
                || "ICON_STOCK".equals(event) || "ICON_LOADED".equals(event)) {
            return;
        }
        mst2.eu.cluster.MenuBridge.event(detail == null ? "menu: " + event : "menu: " + event + " " + detail);
    }

    static synchronized void failure(String event, Throwable error) {
        if (loggedFailures.add(event)) {
            mst2.eu.cluster.MenuBridge.failure();
            mst2.eu.cluster.MenuBridge.event("menu: " + event + " " + error);
        }
    }
}
