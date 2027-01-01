#pragma once
#include <QCheckBox>
#include <functional>
#include "LiveFlow.h"
#include "Settings.h"
#include <QTimer>
#include <QWidget>

class QCheckBox; class QComboBox; class QLabel; class QPushButton; class QSlider; class QSystemTrayIcon;

// The app's window. Down the left side, on/off and the stages a frame goes through, each with its current value;
// at the right, the picked stage's settings, or the home page with what changes from day to day.
// Every change is saved at once; parameters reach a running Live Flow live, mode/FG restart it.
class MainWindow : public QWidget {
    Q_OBJECT
public:
    // ngxDir: where a chosen DLL is copied (default: the app's data folder /ngx)
    MainWindow(LiveFlow *lf, const QString &settingsFile, const QString &ngxDir = {}, QWidget *parent = nullptr);
    ~MainWindow() override;
    bool useDll(const QString &fileOrDir); // validates, copies, saves; false shows why
private:
    void downloadSr(std::function<void(bool ok)> done); // the current runner's DLSS SR file into srDllDir()
    bool srNative() const;
    bool srEngineReady(const QString &engine) const; // its files are there
    void downloadSrEngine(const QString &engine, std::function<void(bool ok)> done);
    void chooseSrEngine(const QString &engine);
    void runnerChanged(); // m_s.winePath is new: with Super Resolution on, its file may have to be downloaded first
    void showSrInfo();
    // url into path (a failure keeps the old file); progress shown in `status` as "<what>… n%".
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
    void removeGamePreset(const QString &game);
    bool dropGamePreset();    // undoes the captured game's preset; true when there was one
    void showPipeline();      // the pipeline settings into the controls and a running Live Flow
    void showUpscaling();     // Resolution and SR model follow the Upscaling switch
    Settings globalSettings() const;
    void onTargetClass(const QString &cls);
public:
    void applyGamePreset(const QString &cls); // that game's stored preset into the UI and a running Live Flow, for this session
    void toggle();
public slots:
    void showInTray(); // starts out of sight: in the tray, or minimized without one
    void bringUp(); // shown, restored and in front (tray, or the app started again)
signals:
    // the user picked another language: the app makes the window again in it (settings already saved)
    void languageRequested(const QString &code);
public:
    enum Page { Home, Capture, Network, SuperRes, FrameGen, Display, Preferences, Driver, InGame, PageCount }; // Driver: only on Mesa's NVK; InGame: OptiScaler
    void showPage(int page);
    int page() const;
protected:
    void closeEvent(QCloseEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;
private:
    void applyLook(const QString &name);
    void onSlider();
    void showParams(const LookParams &p);
    void save();
    QTimer m_saveSoon; // a slider being dragged: saved once it rests
    void restartIfOn();
    void applyFrameGen(); // to a running Live Flow, without stopping the network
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
    bool m_updating = false;
    QWidget *buildSidebar();
    QWidget *buildHome();
    QWidget *buildCapture();
    QWidget *buildNetwork();
    QWidget *buildSuperRes();
    QWidget *buildFrameGen();
    QWidget *buildDisplay();
    QWidget *buildDriver();
    void showDriver(); // its bar and the notice follow the driver in use
    QWidget *buildPreferences();
    void fillRunners(); // the Wines found now and the choice between them and the native way
    void showRunner();
    void pickRunner(const QString &winePath);
    void fillGames();   // the games with a preset of their own, to remove one without opening it
    void wire(); // the settings into the controls, then the controls to their handlers
    void refresh();      // the bars' values, the home page and the headline follow m_s and Live Flow
    void showFrameGen(); // the frame generation controls, here and on the home page
    void setFrameGen(bool on, int multiplier);
    void setHudOn(bool on);
    void forgetWindow(); // KDE's picker asks again
    class QStackedWidget *m_pages = nullptr;
    QList<class StageBar *> m_bars; // by Page
    struct Grid { class QGridLayout *layout; QList<QWidget *> cells; };
    QList<Grid> m_grids; // the pages' fields: two columns, or one in a narrow window
    QWidget *fields(const QList<QWidget *> &cells);
    int m_columns = 0;
    QPushButton *m_onOff = nullptr;
    QWidget *m_nvkNotice = nullptr, *m_nvkRow = nullptr;
    QLabel *m_nvkNoticeText = nullptr, *m_notice = nullptr; // m_notice: Live Flow runs, but not as asked
    QWidget *m_windowField = nullptr, *m_monitorField = nullptr, *m_hudStats = nullptr;
    QComboBox *m_mode = nullptr, *m_monitor = nullptr;
    class Option *m_withWine = nullptr, *m_native = nullptr;
    QLabel *m_wineNote = nullptr, *m_prefixNote = nullptr, *m_supportNote = nullptr;
    QPushButton *m_prefixReset = nullptr;
    class QVBoxLayout *m_games = nullptr;
    void fillMonitors();
    QLabel *m_warning = nullptr, *m_status = nullptr, *m_error = nullptr, *m_headline = nullptr, *m_sub = nullptr;
    class Choices *m_look = nullptr, *m_homeLook = nullptr, *m_homeFg = nullptr;
    QComboBox *m_mult = nullptr, *m_passes = nullptr, *m_style = nullptr, *m_fgEngine = nullptr, *m_wine = nullptr, *m_srModel = nullptr, *m_srEngine = nullptr;
    QLabel *m_fgNote = nullptr, *m_homeScreen = nullptr;
    QPushButton *m_homeWindow = nullptr;
    QSlider *m_intensity = nullptr, *m_tone = nullptr, *m_structure = nullptr, *m_skin = nullptr;
    QCheckBox *m_fg = nullptr, *m_hud = nullptr, *m_homeHud = nullptr;
    bool m_fgDownloading = false;
    double m_fps = -1, m_shownFps = 0, m_netMs = 0; // the last second's; -1: none yet
    QString m_gameClass;        // captured window's class (window mode), for the per-game presets
    QString m_overrideClass;    // whose profile is merged into m_s right now ("" = none); kept out of the saved file
    Settings m_preGameOverride; // the user's settings as they were before the first game profile took over
    Settings m_appliedProfile;  // m_s as the profile left it: fields still equal to it were not touched by the user
    class QAction *m_saveGame = nullptr, *m_delGame = nullptr;
    void makeTray();
    QSystemTrayIcon *m_tray = nullptr;
    bool m_wantsTray = false; // minimized only until there is a tray
};
