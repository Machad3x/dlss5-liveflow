#pragma once
#include "WineEnv.h"
#include <QDialog>
#include <QTimer>
#include <functional>
#include <memory>

class Compare; class Progress; class QBoxLayout; class QLabel; class QNetworkAccessManager; class QPushButton; class QScrollArea;
class QStackedWidget; class StageBar; class WorkerClient;

// First run, in four steps down the left side: 1) the DLSS 5 network DLL (downloaded, or a file or folder, copied into
// the app's data), 2) the Wine/Proton build and its prefix, 3) DLSS Super Resolution, which is optional and needs a
// Proton, 4) a picture going through the network live, with before and after to compare.
class SetupWizard : public QDialog { // on Mesa's NVK without the patch there is one more, before the test: Driver
    Q_OBJECT
public:
    explicit SetupWizard(const QString &ngxDir, QWidget *parent = nullptr);
    ~SetupWizard() override;
    // Validates the DLL found at path (a file or a folder holding it) and copies it in; false with the reason shown.
    bool chooseDll(const QString &path);
    QString dllPath() const { return m_dll; }
    // "downloaded" when the Download button got it, "manual" when a file/folder was picked, "" when none.
    QString dllOrigin() const { return m_origin; }
    QString winePath() const;

    enum Step { Network, Wine, SuperRes, Driver, Test, StepCount };
    int step() const;
    void next(); // the Continue button: leaves the step once its work is done
    void go(int step); // entering Test starts it
    bool testPassed() const { return m_test == State::Done; }
    // For the unit tests: starts something else than the real network, without asking for the GPU. Answers why it could not, or "".
    std::function<QString(WorkerClient &)> startNetwork;
protected:
    void done(int result) override;
    void resizeEvent(QResizeEvent *e) override;
private:
    enum class State { Idle, Busy, Done, Error };
    QWidget *buildNetwork();
    QWidget *buildWine();
    QWidget *buildSuperRes();
    QWidget *buildTest();
    void refresh(); // every step's widgets, the bars and the buttons, from the state below
    void downloadNetwork();
    void downloadSr();
    void checkSr(); // whether the chosen runner's DLSS SR file is already here
    void prepareWine();
    void startTest();
    QString startWorker(); // empty: it is starting
    void feedTest();
    void stopTest();
    void failTest(const QString &why);
    WineInfo wine() const { return m_wineList.value(m_wine); }

    void found(const QString &dll, const QString &origin);

    QString m_ngxDir, m_dll, m_origin, m_dllVersion, m_srVersion;
    QList<WineInfo> m_wineList;
    int m_wine = 0;
    bool m_needsNvk = false; // the Driver step shows; it stays once the driver is built
    int beside(int by) const; // the step after (1) or before (-1) this one
    QLabel *m_intro;
    QNetworkAccessManager *m_net;
    State m_network = State::Idle, m_prefix = State::Idle, m_sr = State::Idle, m_test = State::Idle;
    int m_percent = 0;   // of the running download; 100: it is being checked and installed
    unsigned m_arch = 0; // the GPU's, once known
    std::unique_ptr<WorkerClient> m_worker; // while the test page is open
    QTimer m_feed, m_stall;
    int m_run = 0; // the current test: answers of an earlier one are dropped
    QImage m_picture;
    double m_ms = 0; // the best: with only this to do, the card soon slows its clock and the time grows
    void showSpeed();

    QList<StageBar *> m_bars;
    QStackedWidget *m_pages;
    QPushButton *m_cancel, *m_back, *m_next, *m_open;
    struct Job { QWidget *box; QLabel *text, *percent; Progress *bar; }; // a running download
    struct Result { QWidget *box; QLabel *title, *note; };               // a green tick
    Job job();
    Result result();
    static void showJob(const Job &j, bool visible, const QString &text = {}, int percent = -1);
    QLabel *m_dllTitle, *m_dllStatus, *m_wineStatus, *m_srTitle, *m_srStatus, *m_testTitle, *m_testLead, *m_testStatus;
    QWidget *m_dllOffer, *m_dllOwn, *m_srOffer, *m_srNoProton, *m_wineOptions;
    QPushButton *m_dllDownload, *m_srDownload, *m_again;
    QLabel *m_srOptional;
    Job m_dllJob, m_wineJob, m_srJob, m_testJob;
    Result m_dllDone, m_srDone, m_testDone;
    Compare *m_compare;
};
