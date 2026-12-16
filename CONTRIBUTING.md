# Mitwirken bei Filmspind

Danke für dein Interesse! Filmspind ist ein lokales Medienarchiv für Linux in C++23 und Qt 6 / QML. Beiträge sind willkommen – Issues und Pull Requests dürfen auf Deutsch oder Englisch geschrieben werden.

## Fehler melden

- Nutze die [GitHub-Issues](https://github.com/rhodenhenning-commits/filmspind/issues) und möglichst das Bug-Template.
- Nenne Filmspind-Version, Distribution, Desktop-Umgebung (Wayland/X11) und die Schritte zum Reproduzieren.
- Hänge keine Zugangsdaten, persönlichen Daten oder privaten Videodateien an.
- Sicherheitslücken bitte **nicht** öffentlich melden – siehe [SECURITY.md](SECURITY.md).

## Entwicklungsumgebung

Voraussetzungen sind CMake 3.28+, Ninja, ein C++23-Compiler (GCC 14+ oder Clang 17+), Qt 6.8+ sowie Catch2 v3 für die Unit-Tests. Details stehen in [README.md](README.md#voraussetzungen).

```sh
cmake --preset ci
cmake --build --preset ci
cmake --build --preset ci --target filmspind_core_qmllint
ctest --preset ci --output-on-failure --no-tests=error
```

Vor dem Commit:

```sh
clang-format -i src/*.hpp src/*.cpp tests/*.cpp tests/qml/*.cpp
sh -n packaging/appimage.sh
desktop-file-validate packaging/io.github.filmspind.Filmspind.desktop
appstreamcli validate --no-net packaging/io.github.filmspind.Filmspind.metainfo.xml
```

Wichtige Punkte:

- Kleine, fokussierte Änderungen; öffentliche APIs nur bei Bedarf ändern.
- Jede Fehlerkorrektur erhält nach Möglichkeit einen Regressionstest.
- Tests arbeiten ausschließlich mit temporären Datenbanken und Verzeichnissen – niemals mit der echten Bibliothek oder Nutzerdaten.
- Neue sichtbare Texte auf Deutsch und Englisch ergänzen; Shortcuts in `README.md`, `README.en.md` und `ShortcutsDialog.qml` synchron halten.
- Eigene bedienbare Controls brauchen Tastaturfokus (`Tab`, `Enter`/`Leertaste`), sichtbaren Fokusrahmen und passende `Accessible`-Metadaten.
- Keine Netzwerkzugriffe außer explizit gestarteten Downloads und yt-dlp-Updates; keine Telemetrie.
- Originale Videodateien werden weder verändert noch gelöscht.

## Pull Requests

1. Beschreibe in der PR-Vorlage kurz **was** du änderst und **warum**.
2. Halte den PR möglichst klein und thematisch fokussiert.
3. Ergänze Tests und Dokumentation, wenn sich Verhalten oder Oberfläche ändern.
4. Stelle sicher, dass Build, `filmspind_core_qmllint`, `ctest --no-tests=error` und die Formatprüfung lokal ohne neue Fehler oder Warnungen laufen.
5. Aktualisiere bei sichtbaren Änderungen die Screenshots nur mit echten App-Aufnahmen und weise Demo-Daten als fiktiv aus.

## Lizenz

Mit einem Beitrag stimmst du zu, dass dein Beitrag unter der **GNU GPL-3.0-or-later** veröffentlicht wird (siehe [LICENSE.md](LICENSE.md)).
