// All UI texts in one place, for later translation.
// ASCII only until the project fonts with umlauts arrive (phase 08).
#pragma once

// Status bar
#define STR_BAR_SERVER_OFFLINE LV_SYMBOL_WARNING " Server offline"
#define STR_BAR_UPDATE LV_SYMBOL_WARNING " Update empf."
#define STR_BAR_RETRY_FMT LV_SYMBOL_CLOSE " %ds"
#define STR_BAR_TIME_FMT "%02d:%02dz"
#define STR_BAR_NO_TIME "--:--"

// Page names
#define STR_PAGE_CLOCK "Uhr"
#define STR_PAGE_BAND "Band"
#define STR_PAGE_POTA "POTA"
#define STR_PAGE_DX "DX"
#define STR_PAGE_MESH "Mesh"
#define STR_PAGE_NEWS "News"
#define STR_PAGE_SETTINGS "Setup"
#define STR_PAGE_DETAIL "Details"
#define STR_PAGE_HWTEST "Test"

// Splash
#define STR_SPLASH_NAME "oeradio.at"
#define STR_SPLASH_PRODUCT "cockpit"
#define STR_SPLASH_73_FMT "73 de %s"
#define STR_SPLASH_73 "73"

// Data pages
#define STR_STALE_FMT LV_SYMBOL_WARNING " Stand %02d:%02d UTC"
#define STR_WAITING "Warte auf Daten ..."
#define STR_NOTHING_MATCHES "Keine Eintraege (Filter?)"
#define STR_NO_ENTRIES "Keine Eintraege"
#define STR_NONE "-"

#define STR_BAND_SFI "SFI"
#define STR_BAND_K "K"
#define STR_BAND_A "A"
#define STR_BAND_HEADER "Band"
#define STR_BAND_DAY "Tag"
#define STR_BAND_NIGHT "Nacht"
#define STR_COND_GOOD "gut"
#define STR_COND_FAIR "mittel"
#define STR_COND_POOR "schlecht"
#define STR_BAND_SMALL_FMT "X-Ray %s   Wind %s km/s   SSN %s"
#define STR_BAND_VHF_FMT "Aurora: %s   Es Europa: %.12s"
#define STR_YES "ja"
#define STR_NO "nein"
#define STR_BAND_SOURCE "Quelle: HAMQSL.com"

#define STR_POTA_DETAIL_FMT "%s\n%s\n\n%d kHz  %s  %s\nRegion: %s\nSpotter: %s\nAlter: %s\n\n%s"
#define STR_DX_DETAIL_FMT "%s\n\n%d kHz  %s  %s\nSpotter: %s\nAlter: %s\n\n%s"

#define STR_MESH_NODES "Nodes online"
#define STR_MESH_REPEATERS "Repeater online"
#define STR_MESH_MESSAGES "Letzte Nachrichten"
#define STR_MESH_TOP "Top-Repeater"

// Common
#define STR_BACK "Zurueck"
#define STR_NEXT "Weiter"
#define STR_SAVE "Speichern"
#define STR_SAVE_FAILED "Speichern fehlgeschlagen"

// Clock
#define STR_CLOCK_UTC_FMT "%02d:%02d:%02d"
#define STR_CLOCK_LOCAL_FMT "Lokal %02d:%02d   %s %02d.%02d.%04d"
#define STR_CLOCK_UTC "UTC"
#define STR_CLOCK_WEEKDAYS {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"}
#define STR_CLOCK_SUN_FMT "%s   Aufgang %02d:%02dz   Untergang %02d:%02dz"
#define STR_CLOCK_POLAR_DAY_FMT "%s   Sonne geht nicht unter"
#define STR_CLOCK_POLAR_NIGHT_FMT "%s   Sonne geht nicht auf"
#define STR_CLOCK_WAITING "Warte auf Zeit ..."

// Settings
#define STR_MENU_STATION "Rufzeichen und Locator"
#define STR_MENU_WIFI "WLAN"
#define STR_MENU_FILTER "Filter"
#define STR_MENU_DISPLAY "Anzeige und Alarm"
#define STR_MENU_ADVANCED "Erweitert"
#define STR_MENU_HWTEST "Hardwaretest"
#define STR_CALLSIGN "Rufzeichen"
#define STR_LOCATOR "Locator (6-stellig)"
#define STR_BAD_CALLSIGN "Ungueltiges Rufzeichen"
#define STR_BAD_LOCATOR "Ungueltiger Locator, z. B. JN66ur"
#define STR_WIZARD_CALLSIGN "Willkommen! Dein Rufzeichen:"
#define STR_WIZARD_LOCATOR "Dein Standort:"
#define STR_FILTER_BANDS "Baender (keines = alle)"
#define STR_FILTER_MODES "Betriebsarten (keine = alle)"
#define STR_FILTER_PREFIXES "Laender-Praefixe, z. B. OE,DL"
#define STR_BAD_PREFIXES "Nur Buchstaben, Ziffern und Komma"
#define STR_BRIGHTNESS "Helligkeit (klicken, rollen, lang druecken)"
#define STR_ALARM "Alarm"
#define STR_TIMEZONE "Zeitzone (POSIX)"
#define STR_BROKER "Broker-Adresse"
#define STR_BAD_TIMEZONE "Ungueltige Zeitzone"
#define STR_BAD_BROKER "Adresse mit wss://, ws://, mqtts:// oder mqtt://"

// Wi-Fi
#define STR_WIFI_SAVED "Gespeicherte Netze (oben = zuerst)"
#define STR_WIFI_NONE_SAVED "Noch kein WLAN gespeichert"
#define STR_WIFI_SCAN "Netzwerk suchen"
#define STR_WIFI_SCANNING "Suche ..."
#define STR_WIFI_NOT_FOUND "Keine Netze gefunden"
#define STR_WIFI_AP_FMT "%s  (%d dBm%s)"
#define STR_WIFI_OPEN ", offen"
#define STR_WIFI_RAISE "Nach oben"
#define STR_WIFI_DELETE "Loeschen"
#define STR_WIFI_PASSWORD_FMT "Passwort fuer %s"
#define STR_WIFI_SHOW_PASSWORD "anzeigen"
#define STR_WIFI_BAD_PASSWORD "Passwort: leer oder 8 bis 63 Zeichen"
#define STR_WIFI_FULL "Liste voll, erst ein Netz loeschen"

// Hardware test
#define STR_TOUCH_FMT "Touch: %d, %d"
#define STR_TOUCH_NONE "Touch: --"
#define STR_TOUCH_MISSING "Touch: nicht gefunden"
#define STR_KEY_FMT "Taste: %c (0x%02X)"
#define STR_KEY_NONE "Taste: --"
#define STR_KEY_MISSING "Tastatur: nicht gefunden"
#define STR_TRACKBALL_FMT "Ball: oben %u unten %u\nlinks %u rechts %u Klick %u"
#define STR_BATTERY_FMT "Akku: %d mV (%d %%)"
#define STR_BATTERY_NONE "Akku: --"
#define STR_INPUT_HINT "Hier tippen"
#define STR_HWTEST_BRIGHTNESS "Helligkeit"
#define STR_KEY_LIGHT "Tastenlicht"
