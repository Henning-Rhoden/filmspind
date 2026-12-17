#pragma once

#include <QString>

// Lightweight UI language helper (no .qm / lrelease required).
// Source strings in C++ are English; when language is "de", known strings map to German.

namespace AppI18n {

void setLanguage(const QString& language); // "de" | "en"
void installQtTranslations();
[[nodiscard]] QString language();
[[nodiscard]] bool isGerman();

// Translate an English source string to the active UI language.
[[nodiscard]] QString tr(const char* englishSource);
[[nodiscard]] QString tr(const QString& englishSource);

} // namespace AppI18n
