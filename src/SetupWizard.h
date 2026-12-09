#pragma once
#include "WineEnv.h"
#include <QWizard>

class QComboBox; class QLabel; class QPlainTextEdit;

// First run: 1) the DLSS 5 network DLL (file or folder; copied into the app's data),
// 2) the Wine/Proton build and its prefix, 3) one image through the network.
class SetupWizard : public QWizard {
    Q_OBJECT
public:
    explicit SetupWizard(const QString &ngxDir, QWidget *parent = nullptr);
    // Validates the DLL found at path (a file or a folder holding it) and copies it in; false with the reason shown.
    bool chooseDll(const QString &path);
    QString dllPath() const { return m_dll; }
    QString winePath() const;
private:
    bool prepareWine();
    void runSelftest();
    QString m_ngxDir, m_dll;
    QLabel *m_dllStatus, *m_wineStatus, *m_testStatus;
    QComboBox *m_wines;
    QList<WineInfo> m_wineList;
    bool m_wineReady = false, m_testOk = false;
};
