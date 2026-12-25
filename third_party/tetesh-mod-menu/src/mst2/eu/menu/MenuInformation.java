/* Part of the menu of this project, written for mst2d-carplay-aid. It lives in this folder because it is compiled together with files taken from
 * https://github.com/tetesh/mst2-delphi-mod and takes the place of a file of the same name there (same interface, own content).
 * Licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES). */
package mst2.eu.menu;

import de.vw.mib.configuration.ConfigurationManager;
import de.vw.mib.widgets.internal.ServiceManager;

import java.io.File;
import java.io.FileInputStream;
import java.util.Hashtable;

/* Read-only values for the information page, and the switch of the whole menu. */
final class MenuInformation {
    /** The only HMI build the menu attaches to (the build of MST2_EU_VW_P0879D). */
    static final String HMI_0879 = "H29.319.115-201909261449";
    static final String OFF_FILE = "/dev/shmem/mst2-eu-menu.off";
    static final String MARKER = "/extbin/apps/mst2-eu-carplay-maps/.installed";
    static final int FAILURE_LIMIT = 5;

    private MenuInformation() {}

    /** false: kill switch, the file OFF_FILE, or too many failures of the menu in this start. Then the entry leaves the stock menu. */
    public static boolean enabled() {
        try {
            return !mst2.eu.cluster.MenuBridge.killed() && !new File(OFF_FILE).exists()
                    && mst2.eu.cluster.MenuBridge.failures() < FAILURE_LIMIT;
        } catch (Throwable error) {
            return false;
        }
    }

    static String firstLine(String path) {
        FileInputStream in = null;
        try {
            File file = new File(path);
            if (!file.isFile()) return null;
            in = new FileInputStream(file);
            byte[] data = new byte[200];
            int n = in.read(data);
            if (n <= 0) return "";
            String text = new String(data, 0, n, "UTF-8");
            int end = text.indexOf('\n');
            return (end < 0 ? text : text.substring(0, end)).trim();
        } catch (Throwable error) {
            return null;
        } finally {
            if (in != null) try { in.close(); } catch (Throwable ignored) {}
        }
    }

    static Snapshot read() {
        Hashtable values = new Hashtable();
        String installed = firstLine(MARKER);
        if (installed != null && installed.length() != 0) values.put("identity.installed", installed);
        try {
            ConfigurationManager configuration = ServiceManager.configurationManager;
            if (configuration != null) {
                String skin = configuration.getSkinBuildHmiSoftwareVersion();
                if (skin != null) values.put("identity.hmi", skin);
                values.put("identity.skin", Integer.toString(configuration.getCurrentSkinId()));
            }
        } catch (Throwable ignored) {}
        return new Snapshot(values);
    }

    static final class Snapshot {
        private final Hashtable values;
        Snapshot(Hashtable values) { this.values = values; }
        public String value(String id) { return id == null ? null : (String) values.get(id); }
    }
}
