#pragma once
#include <QList>
#include <QString>
#include <utility>

// The app's languages: English is the source; the others come from i18n/liveflow_<code>.ts.
QList<std::pair<QString, QString>> languages(); // code, name in that language
// Installs the translation for code (unknown or "en": none, the English source). Before any widget is made.
bool applyLanguage(const QString &code);
