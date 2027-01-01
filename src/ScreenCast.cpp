#include "ScreenCast.h"
#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusUnixFileDescriptor>
#include <unistd.h>

static const char *kService = "org.freedesktop.portal.Desktop";
static const char *kPath = "/org/freedesktop/portal/desktop";
static const char *kIface = "org.freedesktop.portal.ScreenCast";

ScreenCastReply parseStartResponse(uint code, const QVariantMap &results) {
    ScreenCastReply r;
    if (code != 0) { r.error = CaptureError::Denied; return r; }
    const QVariantList streams = results.value("streams").toList();
    if (streams.isEmpty()) { r.error = CaptureError::PortalMissing; return r; }
    const QVariantList first = streams[0].toList();
    r.node = first.value(0).toUInt();
    r.size = first.value(1).toMap().value("size").toSize();
    r.restoreToken = results.value("restore_token").toString().toUtf8();
    return r;
}

// a(ua{sv}) arrives as a QDBusArgument; turn it into plain QVariants for parseStartResponse.
static QVariantMap normalize(QVariantMap results) {
    const QVariant s = results.value("streams");
    if (!s.canConvert<QDBusArgument>()) return results;
    QVariantList out;
    const QDBusArgument arg = s.value<QDBusArgument>();
    arg.beginArray();
    while (!arg.atEnd()) {
        quint32 node = 0; QVariantMap props;
        arg.beginStructure(); arg >> node >> props; arg.endStructure();
        const QVariant size = props.value("size");
        if (size.canConvert<QDBusArgument>()) {
            int w = 0, h = 0; const QDBusArgument a = size.value<QDBusArgument>();
            a.beginStructure(); a >> w >> h; a.endStructure();
            props["size"] = QSize(w, h);
        }
        out << QVariant::fromValue(QVariantList{node, props});
    }
    arg.endArray();
    results["streams"] = out;
    return results;
}

ScreenCast::ScreenCast(QObject *parent) : QObject(parent) {}
ScreenCast::~ScreenCast() { close(); }

bool ScreenCast::call(const QString &method, const QVariantList &args, const QString &token) {
    // Subscribe to the Request's Response before calling, so it cannot be missed.
    QString sender = QDBusConnection::sessionBus().baseService().mid(1).replace('.', '_');
    QDBusConnection::sessionBus().disconnect(kService, m_requestPath, "org.freedesktop.portal.Request", "Response", this, SLOT(onResponse(uint, QVariantMap)));
    m_requestPath = QString("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
    QDBusConnection::sessionBus().connect(kService, m_requestPath, "org.freedesktop.portal.Request", "Response", this, SLOT(onResponse(uint, QVariantMap)));
    QDBusMessage msg = QDBusMessage::createMethodCall(kService, kPath, kIface, method);
    msg.setArguments(args);
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        m_step = Step::Idle;
        emit failed(CaptureError::PortalMissing, QCoreApplication::translate("ScreenCast", "KDE's capture portal did not answer: ") + reply.errorMessage());
        return false;
    }
    return true;
}

void ScreenCast::start(Settings::Mode mode, const QByteArray &restoreToken) {
    close();
    m_mode = mode; m_restore = restoreToken; m_step = Step::Create;
    const QString t = QString("dlss5lf%1").arg(++m_counter);
    call("CreateSession", {QVariantMap{{"handle_token", t}, {"session_handle_token", t + "s"}}}, t);
}

void ScreenCast::onResponse(uint code, const QVariantMap &raw) {
    const QString t = QString("dlss5lf%1").arg(++m_counter);
    switch (m_step) {
    case Step::Create:
        if (code != 0) { m_step = Step::Idle; emit failed(CaptureError::Denied, QCoreApplication::translate("ScreenCast", "The capture was cancelled.")); return; }
        m_session = raw.value("session_handle").toString();
        m_step = Step::Select;
        {
            QVariantMap opts{{"handle_token", t}, {"types", uint(m_mode == Settings::Mode::Window ? 2 : 1)},
                             {"multiple", false}, {"cursor_mode", uint(1)} /* hidden: the real one is over the overlay */, {"persist_mode", uint(2)}};
            if (!m_restore.isEmpty()) opts["restore_token"] = QString::fromUtf8(m_restore);
            call("SelectSources", {QVariant::fromValue(QDBusObjectPath(m_session)), opts}, t);
        }
        return;
    case Step::Select:
        if (code != 0) { m_step = Step::Idle; emit failed(CaptureError::Denied, QCoreApplication::translate("ScreenCast", "The capture was cancelled.")); return; }
        m_step = Step::Start;
        call("Start", {QVariant::fromValue(QDBusObjectPath(m_session)), QString(), QVariantMap{{"handle_token", t}}}, t);
        return;
    case Step::Start: {
        m_step = Step::Idle;
        const ScreenCastReply r = parseStartResponse(code, normalize(raw));
        if (r.error == CaptureError::Denied) { emit failed(r.error, QCoreApplication::translate("ScreenCast", "You did not allow the capture.")); return; }
        if (r.error != CaptureError::None) { emit failed(r.error, QCoreApplication::translate("ScreenCast", "The portal delivered no image.")); return; }
        QDBusMessage msg = QDBusMessage::createMethodCall(kService, kPath, kIface, "OpenPipeWireRemote");
        msg.setArguments({QVariant::fromValue(QDBusObjectPath(m_session)), QVariantMap{}});
        const QDBusReply<QDBusUnixFileDescriptor> fd = QDBusConnection::sessionBus().call(msg);
        if (!fd.isValid() || !fd.value().isValid()) { emit failed(CaptureError::PipeWire, QCoreApplication::translate("ScreenCast", "Could not open PipeWire.")); return; }
        emit ready(::dup(fd.value().fileDescriptor()), r.node, r.size, r.restoreToken.isEmpty() ? m_restore : r.restoreToken);
        return;
    }
    case Step::Idle: return;
    }
}

void ScreenCast::close() {
    if (!m_session.isEmpty())
        QDBusConnection::sessionBus().call(QDBusMessage::createMethodCall(kService, m_session, "org.freedesktop.portal.Session", "Close"), QDBus::NoBlock);
    m_session.clear();
    m_step = Step::Idle;
}
