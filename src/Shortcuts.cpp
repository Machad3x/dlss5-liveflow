#include "Shortcuts.h"
#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QRandomGenerator>

namespace {
const char *kService = "org.freedesktop.portal.Desktop", *kPath = "/org/freedesktop/portal/desktop",
           *kIface = "org.freedesktop.portal.GlobalShortcuts";
struct Shortcut { QString id; QVariantMap props; };
QDBusArgument &operator<<(QDBusArgument &a, const Shortcut &s) { a.beginStructure(); a << s.id << s.props; a.endStructure(); return a; }
const QDBusArgument &operator>>(const QDBusArgument &a, Shortcut &s) { a.beginStructure(); a >> s.id >> s.props; a.endStructure(); return a; }
}
Q_DECLARE_METATYPE(Shortcut)

Shortcuts::Shortcuts(QObject *parent) : QObject(parent) {
    qDBusRegisterMetaType<Shortcut>();
    qDBusRegisterMetaType<QList<Shortcut>>();
}

void Shortcuts::call(const QString &method, const QVariantList &args, const QString &token) {
    const QString sender = QDBusConnection::sessionBus().baseService().mid(1).replace('.', '_');
    m_request = QString("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
    QDBusConnection::sessionBus().connect(kService, m_request, "org.freedesktop.portal.Request", "Response", this, SLOT(onResponse(uint, QVariantMap)));
    QDBusMessage msg = QDBusMessage::createMethodCall(kService, kPath, kIface, method);
    msg.setArguments(args);
    QDBusConnection::sessionBus().call(msg, QDBus::NoBlock);
}

void Shortcuts::bind() {
    const QString t = QString("lfsc%1").arg(QRandomGenerator::global()->generate());
    call("CreateSession", {QVariantMap{{"handle_token", t}, {"session_handle_token", t + "s"}}}, t);
}

void Shortcuts::onResponse(uint code, const QVariantMap &results) {
    QDBusConnection::sessionBus().disconnect(kService, m_request, "org.freedesktop.portal.Request", "Response", this, SLOT(onResponse(uint, QVariantMap)));
    if (code != 0) return; // the user declined or the portal is missing: no global shortcut
    if (m_session.isEmpty()) {
        m_session = results.value("session_handle").toString();
        QDBusConnection::sessionBus().connect(kService, kPath, kIface, "Activated", this,
                                              SLOT(onActivated(QDBusObjectPath, QString, qulonglong, QVariantMap)));
        const QList<Shortcut> list{{"toggle", {{"description", QCoreApplication::translate("Shortcuts", "Turn Live Flow on/off")}, {"preferred_trigger", "CTRL+ALT+l"}}}};
        const QString t = QString("lfsc%1").arg(QRandomGenerator::global()->generate());
        call("BindShortcuts", {QVariant::fromValue(QDBusObjectPath(m_session)), QVariant::fromValue(list), QString(), QVariantMap{{"handle_token", t}}}, t);
    } else {
        m_bound = true;
    }
}

void Shortcuts::onActivated(const QDBusObjectPath &session, const QString &id, qulonglong, const QVariantMap &) {
    if (session.path() == m_session && id == "toggle") emit toggled();
}
