## Was ändert dieser Pull Request?

<!-- Kurze Beschreibung der Änderung. -->

## Warum?

<!-- Problem oder Auslöser; ggf. Issue verlinken (z. B. Fixes #123). -->

## Prüfung

- [ ] Build läuft ohne neue Fehler/Warnungen
- [ ] `filmspind_core_qmllint` läuft fehlerfrei
- [ ] `ctest --preset ci --no-tests=error` läuft fehlerfrei
- [ ] `clang-format` angewandt und Formatprüfung läuft durch
- [ ] Regressionstest ergänzt (falls Fehlerkorrektur)
- [ ] Sichtbare Texte auf Deutsch und Englisch ergänzt (falls nötig)
- [ ] Dokumentation/Shortcuts/Screenshots aktualisiert (falls nötig)

## Sicherheit & Daten

- [ ] Keine Zugangsdaten, Nutzerdaten oder privaten Videodateien im Diff
- [ ] Tests verwenden ausschließlich temporäre Datenbanken/Verzeichnisse
- [ ] Keine neuen Netzwerkzugriffe ohne ausdrückliche Nutzeraktion
