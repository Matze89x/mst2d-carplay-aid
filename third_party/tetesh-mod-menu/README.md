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
| `NativeModMenu.java` | taken over, changed: title "CarPlay AID"; only HMI build H29.319.115; no own pictures in the skin folders (the entry shows the icon of the stock template item); choices come from `MenuSettings`; `retire()` for the kill switch |
| `MenuBootstrap.java` | taken over, changed: no restart handling (`MenuReboot`, `MenuBootReboot` left out); `start()` returns whether the timer runs; the entry leaves the stock menu when the menu is switched off |
| `SkinResources.java`, `StockSettingsStyle.java` | taken over, only the package name changed |
| `MenuCatalog.java`, `MenuSettings.java`, `MenuInformation.java`, `MenuService.java`, `MenuDiagnostics.java` | written for this project (same class names and interface as in the original, own content): German/English texts, the option files of this project, no native helper, no restart |

Not taken over: the installer, the native settings helper, the Android Auto pages, the restart logic, the picture files, and everything the
original marks as "provenance-pending".

## Behaviour

- Starts with the HMI bundle of this project (no change to the boot class path, no stock class replaced).
- Off: the kill switch of the project, the file `/dev/shmem/mst2-eu-menu.off`, or 5 different failures of the menu in one start.
- Save writes the RAM option files `/dev/shmem/mst2-eu-<name>` and `/persistence/mst2-eu-menu.conf`; nothing is written to `/extbin`.
  The uninstall removes that file.
- Checked on a computer only (compiles against the radio's own classes; settings logic has a test). Not checked in a radio.
