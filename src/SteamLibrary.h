#pragma once
#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

// The games on this computer and where OptiScaler goes in them. All of it reads the disk: off the GUI thread.

// A text .vdf/.acf file as nested objects, keys in lower case; what follows an error is left out.
QJsonObject parseVdf(const QString &text);

struct SteamGame { QString appId, name, dir; QImage banner; }; // appId: "" for a folder the user added; banner: null without one
QStringList defaultSteamRoots(); // the distribution's, Flatpak's and Snap's
// Installed games of every library of those Steams, by name. Protons, runtimes and other tools are left out.
QList<SteamGame> findSteamGames(const QStringList &roots = defaultSteamRoots());
// The wide picture Steam keeps for a game on this computer (nothing is downloaded); "" when there is none.
QString steamBanner(const QString &root, const QString &appId);

struct GameExe { QString dir, exe; }; // dir: absolute
struct GameFolder { QList<GameExe> exes; bool antiCheat = false; }; // exes: one per folder, the likeliest first
// Where a game's 64-bit Windows program may be: OptiScaler goes beside it. None: a native Linux game, or not a game.
GameFolder inspectGame(const QString &gameDir);
