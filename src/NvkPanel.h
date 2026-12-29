#pragma once
#include "NvkDriver.h"
#include <QWidget>

class Progress; class QLabel; class QPlainTextEdit; class QPushButton;

// What the app says about the patched NVK, and its build with progress and log. Only shows NvkBuilder's state, so
// several of these (the setup's step, the app's page) may come and go during a build.
class NvkPanel : public QWidget {
    Q_OBJECT
public:
    // test: what to run on the new driver; the setup has none, since its own test comes right after.
    // titleRole: textLabel's role for the headline.
    NvkPanel(NvkBuilder *builder, std::function<NvkBuilder::Test()> test, const char *titleRole, QWidget *parent = nullptr);
protected:
    void showEvent(QShowEvent *) override; // looks for what a build needs
private:
    void refresh();
    NvkBuilder *m_b;
    std::function<NvkBuilder::Test()> m_test;
    QLabel *m_title, *m_lead, *m_size, *m_stage, *m_percent, *m_error, *m_command, *m_needs, *m_note, *m_untested;
    QWidget *m_job, *m_missing, *m_done;
    Progress *m_bar;
    QPushButton *m_build, *m_again, *m_cancel, *m_copyLog, *m_recheck, *m_copyCommand;
    QPlainTextEdit *m_log;
};
