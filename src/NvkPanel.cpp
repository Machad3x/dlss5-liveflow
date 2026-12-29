#include "NvkPanel.h"
#include "Style.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QLabel>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

NvkPanel::NvkPanel(NvkBuilder *builder, std::function<NvkBuilder::Test()> test, const char *titleRole, QWidget *parent)
    : QWidget(parent), m_b(builder), m_test(std::move(test)) {
    auto column = [](QWidget *w, int spacing) {
        auto *l = new QVBoxLayout(w); l->setContentsMargins(0, 0, 0, 0); l->setSpacing(spacing);
        return l;
    };
    auto *v = column(this, 24);
    auto *head = new QVBoxLayout; head->setSpacing(14);
    m_title = textLabel({}, titleRole, true); m_title->setObjectName("nvkTitle");
    m_lead = textLabel({}, "lead", true); m_lead->setObjectName("nvkLead");
    head->addWidget(m_title); head->addLayout(upTo(m_lead, 640));
    v->addLayout(head);

    m_done = new QWidget;
    auto *d = new QHBoxLayout(m_done); d->setContentsMargins(0, 0, 0, 0); d->setSpacing(16);
    auto *tick = new QLabel; tick->setPixmap(checkMark(devicePixelRatioF())); tick->setFixedSize(30, 30);
    m_note = textLabel({}, "", true); m_note->setObjectName("nvkResult");
    d->addWidget(tick); d->addWidget(m_note, 1);
    v->addWidget(m_done);

    m_error = textLabel({}, "error", true); m_error->setObjectName("nvkError");
    v->addWidget(m_error);
    m_missing = new QWidget;
    auto *m = column(m_missing, 10);
    m_needs = textLabel({}, "", true); m_needs->setObjectName("nvkNeeds");
    m->addWidget(m_needs);
    m_command = textLabel({}, "", true); m_command->setObjectName("nvkCommand");
    m_command->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_copyCommand = pushButton(tr("Copy command"), "", "nvkCopyCommand");
    m_recheck = pushButton(tr("Check again"), "", "nvkRecheck");
    connect(m_recheck, &QPushButton::clicked, m_b, &NvkBuilder::check);
    auto *actions = new Flow(12); actions->addWidget(m_copyCommand); actions->addWidget(m_recheck);
    connect(m_copyCommand, &QPushButton::clicked, this, [this] { QGuiApplication::clipboard()->setText(m_command->text()); });
    m_untested = textLabel({}, "muted", true); m_untested->setObjectName("nvkUntested");
    m->addWidget(m_command); m->addWidget(m_untested); m->addLayout(actions);
    v->addWidget(m_missing);

    m_job = new QWidget;
    auto *j = column(m_job, 14);
    m_stage = textLabel({}, "lead"); m_stage->setObjectName("nvkStage");
    m_percent = textLabel({}, "lead");
    m_bar = new Progress; m_bar->setObjectName("nvkProgress");
    auto *line = new QHBoxLayout; line->addWidget(m_stage); line->addStretch(1); line->addWidget(m_percent);
    j->addLayout(line); j->addWidget(m_bar);
    v->addWidget(m_job);

    m_build = pushButton({}, "primary", "nvkBuild");
    m_again = pushButton(tr("Test again"), "", "nvkTest");
    m_cancel = pushButton(tr("Cancel"), "", "nvkCancel");
    m_copyLog = pushButton(tr("Copy log"), "", "nvkCopyLog"); m_copyLog->setToolTip(NvkBuilder::logPath());
    m_size = textLabel(tr("Downloads about 100 MB and can take several minutes"), "muted");
    auto *buttons = new Flow(12);
    for (QWidget *w : {static_cast<QWidget *>(m_build), static_cast<QWidget *>(m_cancel), static_cast<QWidget *>(m_again), static_cast<QWidget *>(m_copyLog), static_cast<QWidget *>(m_size)}) buttons->addWidget(w);
    v->addLayout(buttons);

    m_log = new QPlainTextEdit; m_log->setObjectName("nvkLog"); m_log->setAccessibleName(tr("Build log"));
    m_log->setReadOnly(true); m_log->setMaximumBlockCount(5000); m_log->setMinimumHeight(280);
    m_log->setPlainText(m_b->log().join('\n')); m_log->moveCursor(QTextCursor::End);
    v->addWidget(m_log);

    connect(m_build, &QPushButton::clicked, this, [this] { m_log->clear(); m_b->build(m_test ? m_test() : NvkBuilder::Test{}); });
    connect(m_again, &QPushButton::clicked, this, [this] { m_log->clear(); m_b->test(m_test()); });
    connect(m_cancel, &QPushButton::clicked, m_b, &NvkBuilder::cancel);
    connect(m_copyLog, &QPushButton::clicked, this, [this] { QGuiApplication::clipboard()->setText(m_b->log().join('\n')); });
    connect(m_b, &NvkBuilder::changed, this, &NvkPanel::refresh);
    connect(m_b, &NvkBuilder::logged, m_log, &QPlainTextEdit::appendPlainText); // follows the end, unless the user scrolled up
    refresh();
}

void NvkPanel::showEvent(QShowEvent *e) { QWidget::showEvent(e); m_b->check(); }

void NvkPanel::refresh() {
    using S = NvkBuilder::Stage;
    const S s = m_b->stage();
    const NvkPatch p = m_b->patch();
    const bool busy = m_b->busy(), failed = s == S::Failed, ready = p == NvkPatch::Current;
    m_title->setText(busy && s != S::Test ? tr("Compiling the patched NVK") : busy ? tr("Testing on your GPU")
                     : ready ? tr("The patched NVK is in use") : p == NvkPatch::Outdated ? tr("The patched NVK is outdated") : tr("The NVK driver needs a patch"));
    m_lead->setText(ready ? tr("DLSS 5 runs on this driver. Compile it again only if something in it stopped working.")
                    : p == NvkPatch::Outdated ? tr("The driver in use has only part of the patch. Super Resolution and DLSS FG can fail with it, or even crash the GPU. The app can compile the current one.")
                    : tr("Your card runs on Mesa's NVK, and DLSS 5 only works on it with a patch. The app can compile a patched copy in a folder of its own, used only by Live Flow. Your system's Mesa does not change."));
    const QString stages[] = {{}, tr("Checking what is needed"), tr("Downloading Mesa"), tr("Preparing the build"), tr("Compiling"), tr("Installing in the app's folder"), tr("Testing the DLSS 5 network")};
    m_job->setVisible(busy);
    if (busy) m_stage->setText(tr("Step %1 of %2: %3").arg(int(s)).arg(int(S::Test)).arg(stages[int(s)]));
    m_percent->setText(m_b->percent() < 0 ? QString() : QString("%1%").arg(m_b->percent())); m_bar->setValue(m_b->percent());
    m_error->setVisible(failed); m_error->setText(m_b->error());
    const bool lacks = !busy && !m_b->missing().isEmpty(), command = !m_b->installCommand().isEmpty();
    m_missing->setVisible(lacks);
    m_needs->setText((command ? tr("Before compiling, install what is missing on this computer: %1. Run this command in a terminal:")
                              : tr("Before compiling, install what is missing on this computer: %1. Use your system's package manager.")).arg(m_b->missing()));
    m_command->setText(m_b->installCommand()); m_command->setVisible(command); m_copyCommand->setVisible(command);
    QStringList notes; // pacman's command is the only one that was tried
    if (m_b->installCommand().contains(" apt ")) notes << tr("This command also needs the source repositories (deb-src) enabled in apt.");
    if (!m_b->installCommand().contains(" pacman ")) notes << tr("Not tested on this distribution yet, only on Arch Linux and its derivatives.");
    m_untested->setText(notes.join(' ')); m_untested->setVisible(!notes.isEmpty());
    m_done->setVisible(s == S::Done);
    m_note->setText(m_b->testMs() > 0 ? tr("The test passed: %1 ms per frame at best.").arg(QLocale().toString(m_b->testMs(), 'f', 1))
                    : !m_test ? tr("The driver is ready. The next step tests it.")
                    : tr("The driver is ready, but not tested. Install the DLSS 5 network, then click Test again."));
    m_build->setVisible(!busy); m_build->setEnabled(!lacks); m_size->setVisible(!busy && !ready && !lacks);
    m_build->setText(ready ? tr("Compile again") : tr("Compile the patched NVK"));
    const char *kind = ready ? "" : "primary";
    if (m_build->property("kind").toString() != kind) { m_build->setProperty("kind", kind); m_build->style()->unpolish(m_build); m_build->style()->polish(m_build); }
    m_cancel->setVisible(busy);
    m_again->setVisible(!busy && ready && m_test);
    m_log->setVisible(busy || !m_b->log().isEmpty()); m_copyLog->setVisible(!busy && !m_b->log().isEmpty());
}
