#pragma once
#include <QDialog>

// "About": the logo, what the app does, and at the bottom the project's GitHub and licenses.
// Modal, in front of the window that opens it.
class AboutDialog : public QDialog {
    Q_OBJECT
public:
    explicit AboutDialog(QWidget *parent = nullptr);
    static constexpr const char *kRepo = "https://github.com/Machad3x/dlss5-liveflow";
protected:
    void paintEvent(QPaintEvent *e) override;
};
