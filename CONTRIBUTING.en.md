# Contributing to Filmspind

Thank you for your interest! Filmspind is a local media archive for Linux built with C++23 and Qt 6 / QML. Contributions are welcome — issues and pull requests may be written in German or English.

## Reporting bugs

- Use [GitHub Issues](https://github.com/rhodenhenning-commits/filmspind/issues) and the bug template if possible.
- Include the Filmspind version, distribution, desktop environment (Wayland/X11), and steps to reproduce.
- Do not attach credentials, personal data, or private video files.
- Do **not** report security vulnerabilities publicly — see [SECURITY.en.md](SECURITY.en.md).

## Development environment

Prerequisites are CMake 3.28+, Ninja, a C++23 compiler (GCC 14+ or Clang 17+), Qt 6.8+, and Catch2 v3 for the unit tests. Details are in [README.en.md](README.en.md#requirements).

```sh
cmake --preset ci
cmake --build --preset ci
cmake --build --preset ci --target filmspind_core_qmllint
ctest --preset ci --output-on-failure --no-tests=error
```

Before committing:

```sh
clang-format -i src/*.hpp src/*.cpp tests/*.cpp tests/qml/*.cpp
sh -n packaging/appimage.sh
desktop-file-validate packaging/io.github.filmspind.Filmspind.desktop
appstreamcli validate --no-net packaging/io.github.filmspind.Filmspind.metainfo.xml
```

Key points:

- Keep changes small and focused; change public APIs only when necessary.
- Add a regression test for each bug fix where possible.
- Tests use only temporary databases and directories — never the real library or user data.
- Add all new visible text in German and English; keep shortcuts synchronized in `README.md`, `README.en.md`, and `ShortcutsDialog.qml`.
- Custom interactive controls need keyboard focus (`Tab`, `Enter`/`Space`), a visible focus ring, and suitable `Accessible` metadata.
- No network access except for explicitly started downloads and yt-dlp updates; no telemetry.
- Original video files are never modified or deleted.

## Pull requests

1. In the PR template, briefly describe **what** you change and **why**.
2. Keep the PR small and focused on one topic.
3. Add tests and documentation when behavior or the interface changes.
4. Make sure the build, `filmspind_core_qmllint`, `ctest --no-tests=error`, and the format check run locally without new errors or warnings.
5. For visible changes, update screenshots only with real app captures and label demo data as fictional.

## License

By contributing, you agree that your contribution is published under the **GNU GPL-3.0-or-later** (see [LICENSE.md](LICENSE.md)).
