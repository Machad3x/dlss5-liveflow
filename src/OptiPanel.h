#pragma once
#include "OptiScaler.h"
#include "SteamLibrary.h"
#include <QAbstractButton>
#include <QPixmap>
#include <QWidget>

class Choices; class Flow; class QHBoxLayout; class Option; class Progress; class QComboBox; class QLabel; class QLineEdit; class QPushButton; class QCheckBox; class QVBoxLayout;

// A game of the library: its banner, its name and whether OptiScaler is in it.
class GameCard : public QAbstractButton {
public:
    GameCard(const SteamGame &game, bool installed, QWidget *parent = nullptr);
    QSize sizeHint() const override { return {230, 150}; }
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QPixmap m_banner;
    bool m_installed, m_plain; // plain: no banner, its name in the place
};

// Puts OptiScaler into the user's games: the library, then the picked game's page with what to install.
class OptiPanel : public QWidget {
    Q_OBJECT
public:
    explicit OptiPanel(QWidget *parent = nullptr);
    void setGames(const QList<SteamGame> &games); // what the scan found
    void openGame(const SteamGame &game);
    void setCard(int rtx); // the card's generation, 20 to 50; 0: not known
protected:
    void showEvent(QShowEvent *) override; // the first time, looks for the games
    void resizeEvent(QResizeEvent *) override;
private:
    void scan();
    void fillCards();
    void showGameFolder(const QString &gameDir, const GameFolder &found);
    void addExeDir(const QString &dir, const QString &exe);
    void exeDirChanged(); // what is installed there into the choices
    void fetchRelease(bool again = false);
    void showRelease();
    void refresh(); // the install's state, sizes and buttons
    OptiRequest request() const;
    QString source() const, channel() const, exeDir() const;
    QWidget *m_library, *m_game, *m_cards, *m_f5, *m_done, *m_job;
    Flow *m_flow;
    QHBoxLayout *m_sources;
    QLabel *m_found, *m_banner, *m_name, *m_state, *m_folderNote, *m_release, *m_unlockedNote, *m_runtimeNote, *m_packsTitle, *m_packsNote, *m_stage, *m_percent, *m_error, *m_size, *m_options;
    QLineEdit *m_search;
    Option *m_sourceF5, *m_sourceUnlocked;
    Choices *m_channel;
    QComboBox *m_exeDir, *m_proxy, *m_runtime;
    QVBoxLayout *m_packs;
    QList<std::pair<OptiPack, QCheckBox *>> m_packChecks;
    QPushButton *m_install, *m_remove, *m_cancel, *m_steam, *m_clear, *m_retry;
    Progress *m_bar;
    QList<SteamGame> m_games;
    SteamGame m_current;
    OptiRelease m_rel;
    QJsonObject m_installed; // the picked folder's
    QString m_foreign;       // the same: an OptiScaler put there by hand
    int m_rtx = 0, m_ask = 0; // m_ask: answers of an older question are dropped
    bool m_scanned = false, m_looking = false, m_wasBusy = false;
};
