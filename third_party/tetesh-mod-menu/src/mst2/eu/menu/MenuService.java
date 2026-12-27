/* Part of the menu of this project, written for mst2d-carplay-aid. It lives in this folder because it is compiled together with files taken from
 * https://github.com/tetesh/mst2-delphi-mod and takes the place of a file of the same name there (same interface, own content).
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

import java.util.Hashtable;

/* Live values of the status page (read again by its Refresh button). */
final class MenuService {
    private MenuService() {}

    static boolean detailPage(String id) {
        return "status".equals(id);
    }

    static Hashtable read(String id) {
        Hashtable values = new Hashtable();
        String[] fixed = {"identity.installed", "identity.hmi", "identity.skin"};
        MenuInformation.Snapshot about = MenuInformation.read();
        for (int i = 0; i < fixed.length; i++) if (about.value(fixed[i]) != null) values.put(fixed[i], about.value(fixed[i]));
        try {
            String[] pairs = mst2.eu.cluster.MenuBridge.status();
            for (int i = 0; i + 1 < pairs.length; i += 2) {
                if (pairs[i + 1] != null && pairs[i + 1].length() != 0) values.put(pairs[i], pairs[i + 1]);
            }
        } catch (Throwable ignored) {}
        return values;
    }
}
