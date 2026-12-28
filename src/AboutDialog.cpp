#include "AboutDialog.h"
#include "Style.h"
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent) {
    setObjectName("about");
    setWindowTitle(tr("About DLSS 5 Live Flow"));
    setModal(true);
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(appStyleSheet());
    setFixedWidth(480);

    auto *v = new QVBoxLayout(this); v->setContentsMargins(36, 36, 36, 28); v->setSpacing(10);

    auto *logo = new QLabel; logo->setObjectName("aboutLogo"); logo->setAlignment(Qt::AlignCenter);
    logo->setPixmap(appIcon().pixmap(QSize(96, 96), devicePixelRatioF()));
    auto *name = new QLabel("DLSS 5 Live Flow"); name->setProperty("role", "strong"); name->setAlignment(Qt::AlignCenter);
    auto *version = new QLabel(tr("Version %1").arg(LF_VERSION)); version->setProperty("role", "muted"); version->setAlignment(Qt::AlignCenter);
    auto *text = new QLabel(tr("Applies NVIDIA's DLSS 5 network live over a window or the whole screen on Linux "
                               "(KDE Plasma on Wayland), with optional frame generation (FLOW MFG) and "
                               "DLSS Super Resolution upscaling."));
    auto *note = new QLabel(tr("An independent project, not affiliated with NVIDIA or NODIX-TECH. Inspired by the "
                               "Live Flow of NODIX-TECH's DLSS 5 Manager, with no code of it."));
    note->setProperty("role", "credit");
    for (QLabel *l : {text, note}) { l->setWordWrap(true); l->setAlignment(Qt::AlignCenter); }

    const QString a = "<a style=\"color:#8fd420; text-decoration:none\" href=\"%1\">%2</a>";
    auto *links = new QLabel(a.arg(kRepo, "GitHub") + "&nbsp;&nbsp;·&nbsp;&nbsp;" +
                             a.arg(QString(kRepo) + "/blob/main/LICENSE", tr("License (MIT)")));
    links->setObjectName("aboutLinks"); links->setAlignment(Qt::AlignCenter);
    links->setOpenExternalLinks(true); links->setTextInteractionFlags(Qt::TextBrowserInteraction);
    auto *third = new QLabel(tr("NVIDIA's DLSS DLLs and runtimes, and the NGX SDK library, are under NVIDIA's terms. dlssg-open (MIT). AMD FidelityFX SDK (MIT). Built with Qt (LGPLv3)."));
    third->setProperty("role", "credit"); third->setWordWrap(true); third->setAlignment(Qt::AlignCenter);
    auto *close = pushButton(tr("Close"));
    connect(close, &QPushButton::clicked, this, &QDialog::accept);

    v->addWidget(logo); v->addSpacing(4); v->addWidget(name); v->addWidget(version); v->addSpacing(10);
    v->addWidget(text); v->addWidget(note); v->addSpacing(12);
    v->addWidget(links); v->addWidget(third); v->addSpacing(6);
    v->addWidget(close, 0, Qt::AlignHCenter);
    for (QWidget *w : findChildren<QWidget *>()) w->ensurePolished(); // the fonts, before measuring
    setFixedHeight(v->heightForWidth(width()));
}
