#pragma once
#include <QObject>
#include <QProcess>

class QScreen;

// KWin's own screencast (zkde_screencast_unstable_v1): a PipeWire feed of one chosen monitor, no portal
// dialog. KWin leaves the requesting client's own windows out of that feed, so the request comes from a
// helper process (this executable with --kwin-cast); our window then shows in the capture like any other.
// KWin offers the protocol only to apps whose .desktop file asks for it (X-KDE-Wayland-Interfaces).
class KWinScreencast : public QObject {
    Q_OBJECT
public:
    explicit KWinScreencast(QObject *parent = nullptr);
    ~KWinScreencast() override;
    // Starts the helper; then exactly one of ready / unavailable / failed, and closed() if KWin ends the feed.
    void streamOutput(QScreen *screen);
    void stop();
signals:
    void ready(quint32 node);
    void unavailable(); // KWin does not offer the protocol to this build: use the portal
    void failed(const QString &message);
    void closed();
private:
    QProcess m_helper;
    bool m_started = false, m_answered = true; // streaming; the helper said how it went (or was stopped)
};

// The helper's main: streams the named screen, prints "node <id>", "unavailable" or "failed <why>",
// and keeps the feed until stdin closes (the app ended or stopped it).
int runKWinCastHelper(const QString &screenName);
