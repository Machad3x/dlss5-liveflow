#pragma once
#include <QObject>
#include <QDBusObjectPath>
#include <QVariantMap>

// Global Ctrl+Alt+L through the xdg-desktop-portal GlobalShortcuts portal (KDE asks the user once).
class Shortcuts : public QObject {
    Q_OBJECT
public:
    explicit Shortcuts(QObject *parent = nullptr);
    void bind();
signals:
    void toggled();
private slots:
    void onResponse(uint code, const QVariantMap &results);
    void onActivated(const QDBusObjectPath &session, const QString &id, qulonglong timestamp, const QVariantMap &options);
private:
    void call(const QString &method, const QVariantList &args, const QString &token);
    QString m_session, m_request;
    bool m_bound = false;
};
