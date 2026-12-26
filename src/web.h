// Einstellungsseite des Geräts (web/index.html) und ihre Schnittstelle.
//
//   GET  /api/config        {"p":{"remain":[Wert,min,max,Standard],…},"host":"…","ntp":"…","zones":["Europe/Berlin",…]}
//   POST /api/config        geänderte Felder, z. B. remain=1&bright=50, auch host und ntp;
//                           Antwort wie GET, dazu "bad":"host" bei ungültigem Namen
//   POST /api/defaults      Einstellungen auf Standard, WLAN bleibt
//   POST /api/reset         alles löschen (auch WLAN) und neu starten
//   POST /api/restart       neu starten
//   POST /api/press         key: boot oder key, long: 0 oder 1 – wie die Tasten am Board
//   GET  /api/screen        since: Nummer; Bild als RGB565 (320x170, niederwertiges Byte zuerst), Nummer in
//                           X-Frame; 204, wenn es sich seitdem nicht geändert hat
//   POST /api/time          t: Uhrzeit des Browsers in ms, force=1 auch bei bekannter Uhrzeit
//   GET  /api/status        WLAN, Uhrzeit, Bildrate, Speicher, Alter der Werte, Zustand der eigenen Abfrage
//   POST /update            JSON der Statuszeile von Claude Code (pc/statusline.sh), Antwort {"ok":true}
//   GET  /install.sh, /install.ps1   Einrichtung der Statuszeile am PC, mit der Adresse des Boards eingesetzt
//   GET  /pc/statusline.sh, /pc/statusline.ps1   die Statuszeile selbst (aus pc/)
//   POST /api/token         token: Token oder Inhalt von .credentials.json, leer = löschen
//   POST /api/fetch         eigene Abfrage bald ausführen
//   POST /api/example       kind: 0 wenig, 1 fast voll, 2 Limit – Testwerte, als Beispiel gekennzeichnet
//   GET  /api/log           Protokoll als Text
//   GET  /api/scan          Netzsuche starten bzw. mit ?poll Ergebnis abholen
//   POST /api/wifi          ssid, pw: Netz speichern und verbinden
//   POST /api/wifi/delete   ssid
//   POST /api/appass        pw: Passwort des Setup-WLANs, leer = offen
//
// Gespeicherte Passwörter und das Token gibt keine dieser Adressen heraus.
#pragma once

namespace web {
void begin();
void loop();
}
