#pragma once
#include <QCheckBox>
#include <functional>
#include "LiveFlow.h"
#include "Settings.h"
#include <QPixmap>
#include <QTimer>
#include <QWidget>

class QCheckBox; class QComboBox; class QLabel; class QPushButton; class QRadioButton; class QSlider; class QSystemTrayIcon;

// The app's window: on/off, capture mode, look and its parameters, frame generation, status.
// Every change is saved at once; parameters reach a running Live Flow live, mode/FG restart it.
class MainWindow : public QWidget {
    Q_OBJECT
public:
    // ngxDir: where a chosen DLL is copied (default: the app's data folder /ngx)
    MainWindow(LiveFlow *lf, const QString &settingsFile, const QString &ngxDir = {}, QWidget *parent = nullptr);
    ~MainWindow() override;
    bool useDll(const QString &fileOrDir); // validates, copies, saves; false shows why
private:
    void downloadSr(std::function<void(bool ok)> done); // nvngx_dlss.dll into srDllDir()
    void showSrInfo();
    // url into path (kept on failure: the old file stays); progress shown in `status` as "<what>… n%".
    void downloadFile(const QUrl &url, const QString &path, const QString &what, QLabel *status, std::function<void(bool ok, QString error)> done);
    void chooseFgEngine(const QString &engine);
    void showFgNote(const QString &engine);
    void updateSr(); // downloads only when NVIDIA's file differs from ours
    void downloadDll();  // first-time: fetch the app's release, verify, install (origin "downloaded")
    void checkDllUpdate(); // offered only for downloaded DLLs: install a newer release
    void removeDll();      // forget the DLL; the download option comes back
    void showDllInfo();
    void updateDllButtons(); // which of download/update/remove the origin allows
    void dllBusyFailed(const QString &error);
    void manualGpuChoice();  // a hand pick turns autoGpu off
    void applyGpuAuto();     // model + scale from the GPU generation when autoGpu
    void updateGameActions(); // the per-game preset actions follow the captured window
    void leaveGame();         // no captured game any more
    bool dropGamePreset();    // undoes the captured game's preset; true when there was one
    void showPipeline();      // the pipeline settings into the controls and a running Live Flow
    void showUpscaling();     // Resolution and SR model follow the Upscaling switch
    Settings globalSettings() const;
    void onTargetClass(const QString &cls);
public:
    void applyGamePreset(const QString &cls); // that game's stored preset into the UI and a running Live Flow, for this session
    void toggle();
public slots:
    void bringUp(); // shown, restored and in front (tray, or the app started again)
signals:
    // the user picked another language: the app makes the window again in it (settings already saved)
    void languageRequested(const QString &code);
public:
    // The background follows the system's colour scheme; a change cross-fades.
    void setDarkBackground(bool dark, bool animate = true);
    bool darkBackground() const { return m_dark; }
    bool backgroundAnimating() const;
protected:
    void closeEvent(QCloseEvent *e) override;
    void paintEvent(QPaintEvent *e) override;
private:
    void applyLook(int index);
    void onSlider();
    void showParams(const LookParams &p);
    void save();
    QTimer m_saveSoon; // a slider being dragged: saved once it rests
    void restartIfOn();
    void showState(LiveFlow::State st, const QString &msg);
    QWidget *appMenuButton();
    LiveFlow *m_lf;
    QString m_file, m_ngxDir;
    QLabel *m_dllInfo = nullptr, *m_srWarning = nullptr, *m_srInfo = nullptr, *m_dllNote = nullptr;
    QPushButton *m_srDownload = nullptr, *m_dllDownload = nullptr, *m_dllUpdate = nullptr, *m_dllRemove = nullptr, *m_changeDll = nullptr;
    QCheckBox *m_upscaler = nullptr, *m_autoGpu = nullptr;
    QComboBox *m_model = nullptr, *m_res = nullptr;
    class QNetworkAccessManager *m_net = nullptr;
    Settings m_s;
    QString m_presetName; // the look "Voltar ao visual" returns to
    bool m_updating = false;
    QPushButton *m_onOff, *m_back;
    QRadioButton *m_window, *m_screen;
    QWidget *m_changeWindow = nullptr, *m_monitorField = nullptr;
    class QComboBox *m_monitor = nullptr;
    void fillMonitors();
    QLabel *m_warning, *m_status, *m_error;
    QComboBox *m_look, *m_mult, *m_passes, *m_style, *m_fgEngine = nullptr;
    QLabel *m_fgNote = nullptr;
    QSlider *m_intensity, *m_tone, *m_structure, *m_skin;
    QCheckBox *m_fg;
    QString m_gameClass;        // captured window's class (window mode), for the per-game presets
    QString m_overrideClass;    // whose profile is merged into m_s right now ("" = none); kept out of the saved file
    Settings m_preGameOverride; // the user's settings as they were before the first game profile took over
    Settings m_appliedProfile;  // m_s as the profile left it: fields still equal to it were not touched by the user
    class QAction *m_saveGame = nullptr, *m_delGame = nullptr;
    QSystemTrayIcon *m_tray = nullptr;
    const QPixmap &background(bool dark);
    bool m_dark = true;
    qreal m_darkness = 1; // 0 the light background, 1 the dark one, between them while it fades
    QPixmap m_bg[2];      // light, dark: at the window's size, drawn again when it changes
    class QVariantAnimation *m_fade;
};
