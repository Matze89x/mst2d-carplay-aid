package mst2.eu.menu;

/* 0.5.3.24 / 0.5.3.25 (mst2d-carplay-aid): the way from the tile "CarPlay AID" of the main menu to the menu inside the App-Connect settings.
 *
 * The radio has its own way to open App-Connect directly on its settings page - its MirrorLink part does it for its key "Settings"
 * (MirrorlinkActivity): it writes 2 into the value 19673 of the radio's own data store and fires the event 1234001688, the event of the
 * App-Connect tile of the main menu. The App-Connect part then goes to the settings page instead of the overview or the picture of the
 * phone, sets the value back to 0, and after "back" it goes on where it would have gone anyway (the phone's picture, or the overview).
 * The tables that say so (statemachines.res, asldatapool.res, modeldatapool.res) are the same files in P0879D and P0883D.
 * 0.5.3.25: the tile uses exactly this way, so it works with a phone connected too.
 *
 * The looks of StockPage (twice a second) do the rest:
 *   the settings page is on the screen and our row is ready -> our first page is opened, done
 *   the overview of App-Connect is on the screen (the radio can choose it) -> its own button "Settings" reports "released", once
 *   neither within the time -> nothing more is done
 * and in every case the value is set back to 0 if the radio has not done it, so that a later press on App-Connect leads where it always led.
 * This class is the rule alone, without classes of the radio, so that it runs on a computer. Not seen in a car. */
final class Jump {
    static final String MAIN = "Sm_B005", SETUP = "Ssm_5458", BUTTON = "Btn_Setup";
    static final int WHERE = 19673, TO_SETUP = 2, NOWHERE = 0, APP_CONNECT = 1234001688;
    static final int LOOKS = 16;      // eight seconds
    static final int WAIT = 0, PRESS = 1, OPEN = 2, END = 3;

    /** the two things of the radio this way uses; the test gives its own */
    interface Radio {
        int get(int id);
        void set(int id, int value);
        void fire(int event);
    }

    private static Radio radio;
    private static int left;
    private static boolean pressed;

    private Jump() {}

    /** The tile was pressed. false: the radio is on a way of its own right now (the value is not 0), nothing is asked. */
    static synchronized boolean start(Radio from) {
        if (from.get(WHERE) != NOWHERE) return false;
        radio = from;
        from.set(WHERE, TO_SETUP);
        from.fire(APP_CONNECT);
        left = LOOKS;
        pressed = false;
        return true;
    }

    static synchronized boolean running() { return left > 0; }

    static synchronized void stop() { left = 0; tidy(); }

    /** Our 2 must not stay behind. */
    private static void tidy() {
        Radio r = radio;
        if (r != null && left <= 0) {
            radio = null;
            if (r.get(WHERE) == TO_SETUP) r.set(WHERE, NOWHERE);
        }
    }

    /** One look. view: the name of the page on the screen; ready: our row on the settings page is drawn and our menu stands at its start. */
    static synchronized int step(String view, boolean ready) {
        if (left <= 0) return END;
        left--;
        int what = WAIT;
        if (SETUP.equals(view)) {
            if (ready) {
                left = 0;
                what = OPEN;
            }
        } else if (MAIN.equals(view) && !pressed) {
            pressed = true;
            Radio r = radio;
            if (r != null && r.get(WHERE) == TO_SETUP) r.set(WHERE, NOWHERE);      // the radio chose its overview: the button leads on, the value is not needed
            what = PRESS;
        }
        if (what == WAIT && left <= 0) what = END;
        tidy();
        return what;
    }
}
