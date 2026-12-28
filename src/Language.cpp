#include "Language.h"
#include <QCoreApplication>
#include <QLocale>
#include <QTranslator>

QList<std::pair<QString, QString>> languages() { return {{"en", "English"}, {"pt_BR", "Português (Brasil)"}, {"zh_CN", "中文"}}; }

bool applyLanguage(const QString &code) {
    static QTranslator *current = nullptr;
    if (current) { QCoreApplication::removeTranslator(current); delete current; current = nullptr; }
    QLocale::setDefault(QLocale(code)); // 11.3 or 11,3
    if (code == "en") return true;
    auto *t = new QTranslator;
    if (!t->load(":/i18n/liveflow_" + code + ".qm")) { delete t; return false; }
    QCoreApplication::installTranslator(t);
    current = t;
    return true;
}
