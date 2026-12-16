# Sicherheitsrichtlinie

## Unterstützte Versionen

Sicherheitsupdates werden für die aktuelle Hauptversion bereitgestellt:

| Version | Unterstützt |
| :--- | :---: |
| 0.6.x | ✅ |
| Älter | ❌ |

## Sicherheitslücke melden

Bitte melde Sicherheitsprobleme **vertraulich** über GitHub Security Advisories:

https://github.com/rhodenhenning-commits/filmspind/security/advisories/new

Bitte öffne für Sicherheitslücken **kein öffentliches Issue**. Falls GitHub Security Advisories nicht verfügbar ist, kontaktiere den Entwickler über das GitHub-Profil.

Hilfreiche Angaben:

- Filmspind-Version und Distribution
- Betroffene Funktion (z. B. Import, Download, yt-dlp-Update, Export)
- Schritte zum Reproduzieren und mögliche Auswirkungen
- Ggf. ein minimales Konzept oder einen Hinweis auf die betroffene Stelle

Bitte keine echten Zugangsdaten, privaten Videodateien oder persönlichen Daten mitschicken; für Beispiele genügen synthetische Daten.

## Umfang

Besonders relevant sind:

- Umgehung der URL- und Host-Prüfung für Downloads oder `yt-dlp`-Updates
- Einschleusen von Argumenten oder Pfaden in `QProcess`-Aufrufe
- Schwächen bei TLS-Prüfung, Redirect-Allowlist und SHA-256-Verifikation von Updates
- CSV-Formel-Injection oder fehlerhafte Escapes in Exporten
- Unbeabsichtigte Netzwerkzugriffe, Telemetrie oder Preisgabe lokaler Daten
- Ausführung von Inhalten aus Metadaten, Thumbnails oder QML-Texten

Kein Sicherheitsproblem im Sinne dieser Richtlinie sind:

- Fehler, die nur mit manipulierten lokalen Dateien und ohne Sicherheitsgrenze auftreten
- Abstürze ohne Sicherheitsauswirkung (bitte als normales Issue melden)
- Probleme in externen Werkzeugen wie `yt-dlp`, `ffmpeg`/`ffprobe` oder einer JavaScript-Runtime (bitte dort melden)

## Ablauf

Wir bemühen uns um eine Bestätigung innerhalb von 72 Stunden und halten dich während der Klärung auf dem Laufenden. Nach der Behebung wird die Lücke – nach Absprache – im Changelog genannt.
