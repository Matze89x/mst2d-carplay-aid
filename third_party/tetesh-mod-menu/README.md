# Menu (third-party code, own licence)

**Deutsch.** Dieser Ordner enthält das Menü "CarPlay AID" im Hauptmenü des Radios. Die Bildschirm-Teile stammen aus dem Projekt
[tetesh/mst2-delphi-mod](https://github.com/tetesh/mst2-delphi-mod) (Stand `77d49a3`) und wurden für dieses Projekt geändert.
**Für diesen Ordner gilt NICHT die MIT-Lizenz des übrigen Repositorys, sondern die PolyForm Noncommercial License 1.0.0**
(`LICENSES/PolyForm-Noncommercial-1.0.0.md`): nur nichtkommerzielle Nutzung.

**English.** This folder holds the menu "CarPlay AID" in the main menu of the radio. The screen parts come from
[tetesh/mst2-delphi-mod](https://github.com/tetesh/mst2-delphi-mod) (revision `77d49a3`) and were changed for this project.
**This folder is NOT under the MIT licence of the rest of the repository but under the PolyForm Noncommercial License 1.0.0**
(`LICENSES/PolyForm-Noncommercial-1.0.0.md`): noncommercial use only.

Required Notice: Copyright (c) 2026 tetesh (https://github.com/tetesh)

## Files

| File | Origin |
|---|---|
| `NativeModMenu.java` | taken over, changed: title "CarPlay AID"; only the HMI builds H29.319.115 (P0879D) and, from beta.40 as in the original, H29.319.120 (P0883D), see `SkinBuilds.java`; no own pictures in the skin folders (the entry shows the icon of the stock template item); choices come from `MenuSettings`; Save and Discard in the header of every page, Save stays on the page; choice pages scroll; `retire()` for the kill switch; the main menu is looked for with `MenuView` |
| `MenuBootstrap.java` | taken over, changed: no restart handling (`MenuReboot`, `MenuBootReboot` left out); `start()` returns whether the timer runs; the entry leaves the stock menu when the menu is switched off |
| `SkinResources.java`, `StockSettingsStyle.java` | taken over, only the package name changed |
| `MenuView.java` | written for this project: finds the main menu also when another screen layer lies above it (after the first use of voice control the entry stayed away until the next start) |
| `SkinBuilds.java` | written for this project (beta.40): the two HMI builds the menu attaches to, in one place, so that a test can check them |
| `MenuCatalog.java`, `MenuSettings.java`, `MenuInformation.java`, `MenuService.java`, `MenuDiagnostics.java` | written for this project (same class names and interface as in the original, own content): German, English and Polish texts (setting "Language", automatic by default), the option files of this project, no native helper, no restart |
| `MenuLanguages.java`, `texts/*.txt` | written for this project (beta.47): the texts of the menu in 24 further languages. The text files (one per language, `key=text`) are the source; `node tools/menu-languages.cjs` makes the Java file from them, and a test checks that the two agree. Corrections go into the text file. |

Not taken over: the installer, the native settings helper, the Android Auto pages, the restart logic, the picture files, and everything the
original marks as "provenance-pending".

## Behaviour

- Starts with the HMI bundle of this project (no change to the boot class path, no stock class replaced).
- Off: the kill switch of the project, the file `/dev/shmem/mst2-eu-menu.off`, or 5 different failures of the menu in one start.
- Save writes the RAM option files `/dev/shmem/mst2-eu-<name>` and `/persistence/mst2-eu-menu.conf`; nothing is written to `/extbin`.
  The uninstall removes that file.
- Used in one car (AID2 fork, HMI build H29.319.115). It compiles against the radio's own classes, and the settings logic has a test.
