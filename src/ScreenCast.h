#pragma once
#include "Settings.h"
#include <QObject>
#include <QSize>
#include <QVariantMap>

enum class CaptureError { None, Denied, PortalMissing, PipeWire };

struct ScreenCastReply {
    CaptureError error = CaptureError::None;
    quint32 node = 0;
    QSize size;
    QByteArray restoreToken;
};

// Pure part of the portal's Start response. `streams` must already be a QVariantList of
// QVariantList{node, props-map} (ScreenCast converts the D-Bus struct form before calling).
ScreenCastReply parseStartResponse(uint code, const QVariantMap &results);

// xdg-desktop-portal ScreenCast: CreateSession -> SelectSources -> Start -> OpenPipeWireRemote.
class ScreenCast : public QObject {
    Q_OBJECT
public:
    explicit ScreenCast(QObject *parent = nullptr);
    ~ScreenCast() override;
    void start(Settings::Mode mode, const QByteArray &restoreToken);
    void close();
signals:
    void ready(int pwFd, quint32 nodeId, QSize size, QByteArray newRestoreToken); // the receiver owns pwFd
    void failed(CaptureError error, QString message);
private slots:
    void onResponse(uint code, const QVariantMap &results);
private:
    bool call(const QString &method, const QVariantList &args, const QString &token);
    enum class Step { Idle, Create, Select, Start } m_step = Step::Idle;
    Settings::Mode m_mode = Settings::Mode::Window;
    QByteArray m_restore;
    QString m_session, m_requestPath;
    int m_counter = 0;
};
