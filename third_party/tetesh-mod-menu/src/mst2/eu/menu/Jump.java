package mst2.eu.menu;

/* 0.5.3.24 (mst2d-carplay-aid): the way from the tile "CarPlay AID" of the main menu to the menu inside the App-Connect settings of the radio.
 *
 * The radio has no address for its settings page: only the button "Settings" on the App-Connect page leads there. So the tile asks the radio
 * for the App-Connect page (the way the radio's own parts ask for a content), and the looks of StockPage (twice a second) do the rest:
 *   the App-Connect page is on the screen   -> its own button "Settings" reports "released", once
 *   the settings page is on the screen and our row is ready -> our first page is opened, done
 *   neither within the time                  -> nothing more is done
 * This class is the rule alone, without classes of the radio, so that it runs on a computer. Not seen in a car. */
final class Jump {
    static final String MAIN = "Sm_B005", SETUP = "Ssm_5458", BUTTON = "Btn_Setup";
    static final int LOOKS = 16;      // eight seconds
    static final int WAIT = 0, PRESS = 1, OPEN = 2, END = 3;

    private static int left;
    private static boolean pressed;

    private Jump() {}

    static synchronized void start() { left = LOOKS; pressed = false; }

    static synchronized boolean running() { return left > 0; }

    static synchronized void stop() { left = 0; }

    /** One look. view: the name of the page on the screen; ready: our row on the settings page is drawn and our menu stands at its start. */
    static synchronized int step(String view, boolean ready) {
        if (left <= 0) return END;
        left--;
        if (SETUP.equals(view)) {
            if (ready) {
                left = 0;
                return OPEN;
            }
        } else if (MAIN.equals(view) && !pressed) {
            pressed = true;
            return PRESS;
        }
        return left > 0 ? WAIT : END;
    }
}
