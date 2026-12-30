// Written for mst2d-carplay-aid (beta.40), no part of https://github.com/tetesh/mst2-delphi-mod; licence of this folder: PolyForm Noncommercial 1.0.0 (see ../../../../LICENSES).
package mst2.eu.menu;

/** The HMI builds the menu attaches to, as the radio names them in its skin ("B" + build). No other build gets a tile. */
final class SkinBuilds {
    /** HMI build of MST2_EU_VW_P0879D. It has the generated resource table (StockSettingsStyle). */
    static final String HMI_0879 = "H29.319.115-201909261449";
    /** HMI build of MST2_EU_VW_P0883D. The launcher takes its styling from the active stock item, as in the original menu. */
    static final String HMI_0883 = "H29.319.120-202003251528";

    private SkinBuilds() {}

    static boolean is0879(String skinBuild) {
        return "B".concat(HMI_0879).equals(skinBuild);
    }

    static boolean known(String skinBuild) {
        return is0879(skinBuild) || "B".concat(HMI_0883).equals(skinBuild);
    }
}
