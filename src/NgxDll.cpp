#include "NgxDll.h"
#include <QStandardPaths>
#include <QCoreApplication>
#include <QDir>
extern "C" {
#include "arch_scan.h"
}
#include <QDirIterator>
#include <QFile>
#include <QCryptographicHash>
#include <QFileInfo>
#include <cstring>

namespace {
struct Pe {
    const uchar *d = nullptr; qint64 size = 0; quint32 secTable = 0, nSec = 0;
    template <class T> bool rd(qint64 off, T &out) const {
        if (off < 0 || off + qint64(sizeof(T)) > size) return false;
        std::memcpy(&out, d + off, sizeof(T)); return true;
    }
    qint64 rvaToOff(quint32 rva) const {
        for (quint32 i = 0; i < nSec; i++) {
            const qint64 s = secTable + i * 40;
            quint32 vsize, va, rsize, raw;
            if (!rd(s + 8, vsize) || !rd(s + 12, va) || !rd(s + 16, rsize) || !rd(s + 20, raw)) return -1;
            if (rva >= va && rva < va + qMax(vsize, rsize)) return qint64(raw) + (rva - va);
        }
        return -1;
    }
};
} // namespace

NgxDllInfo validateNgxDll(const QString &path) {
    NgxDllInfo info;
    QFile f(path);
    if (!f.exists()) { info.error = QCoreApplication::translate("NgxDll", "The file does not exist."); return info; }
    if (!f.open(QIODevice::ReadOnly)) { info.error = QCoreApplication::translate("NgxDll", "Could not open the file."); return info; }
    Pe pe; pe.size = f.size(); pe.d = f.map(0, pe.size);
    const QString notPe = QCoreApplication::translate("NgxDll", "The file is not a valid Windows DLL.");
    quint32 lfanew = 0, sig = 0; quint16 machine = 0, nSec = 0, optSize = 0, magic = 0;
    if (!pe.d || pe.size < 64 || std::memcmp(pe.d, "MZ", 2) != 0 || !pe.rd(0x3C, lfanew) ||
        !pe.rd(lfanew, sig) || sig != 0x4550 || !pe.rd(lfanew + 4, machine) || !pe.rd(lfanew + 6, nSec) ||
        !pe.rd(lfanew + 20, optSize) || !pe.rd(lfanew + 24, magic)) { info.error = notPe; return info; }
    if (machine != 0x8664 || magic != 0x20B) { info.error = QCoreApplication::translate("NgxDll", "The DLL is not 64-bit."); return info; }
    pe.secTable = lfanew + 24 + optSize; pe.nSec = nSec;

    quint32 expRva = 0, nNames = 0, namesRva = 0;
    bool found = false;
    if (pe.rd(lfanew + 24 + 112, expRva) && expRva) {
        const qint64 exp = pe.rvaToOff(expRva);
        if (exp >= 0 && pe.rd(exp + 24, nNames) && pe.rd(exp + 32, namesRva)) {
            const qint64 names = pe.rvaToOff(namesRva);
            for (quint32 i = 0; names >= 0 && i < nNames && !found; i++) {
                quint32 nameRva = 0; if (!pe.rd(names + 4 * i, nameRva)) break;
                const qint64 o = pe.rvaToOff(nameRva);
                static const char want[] = "NVSDK_NGX_VULKAN_Init_Ext";
                found = o >= 0 && o + qint64(sizeof want) <= pe.size && std::memcmp(pe.d + o, want, sizeof want) == 0;
            }
        }
    }
    if (!found) { info.error = QCoreApplication::translate("NgxDll", "The DLL has no NVSDK_NGX_VULKAN_Init_Ext (it is not the DLSS 5 network)."); return info; }

    for (quint32 i = 0; i < pe.nSec; i++) { // VS_FIXEDFILEINFO lives in .rsrc
        const qint64 s = pe.secTable + i * 40;
        if (s + 40 > pe.size || std::memcmp(pe.d + s, ".rsrc", 5) != 0) continue;
        quint32 rsize = 0, raw = 0; pe.rd(s + 16, rsize); pe.rd(s + 20, raw);
        static const uchar magicSig[] = {0xBD, 0x04, 0xEF, 0xFE};
        const uchar *beg = pe.d + raw, *end = pe.d + qMin<qint64>(pe.size, qint64(raw) + rsize);
        const uchar *hit = std::search(beg, end, magicSig, magicSig + 4);
        quint32 ms = 0, ls = 0;
        if (hit != end && pe.rd(hit - pe.d + 8, ms) && pe.rd(hit - pe.d + 12, ls))
            info.version = QString("%1.%2.%3.%4").arg(ms >> 16).arg(ms & 0xFFFF).arg(ls >> 16).arg(ls & 0xFFFF);
    }
    // The worker patches the GPU-architecture switch it finds by its byte pattern (RIP-relative, so the
    // file bytes match the loaded image): a build without exactly one such switch cannot run here.
    size_t callOff = 0, afterOff = 0;
    if (find_arch_check(pe.d, size_t(pe.size), &callOff, &afterOff) != 1) {
        info.error = QString(QCoreApplication::translate("NgxDll", "This DLSS 5 network version (%1) is not supported: the app does not recognise its code.")).arg(info.version);
        return info;
    }
    info.ok = true;
    return info;
}

QString findNgxDllIn(const QString &dirOrFile) {
    const QFileInfo fi(dirOrFile);
    if (fi.isFile()) return fi.absoluteFilePath();
    if (!fi.isDir()) return {};
    for (const char *rel : {"dlss 5/new/nvngx_dlssnr.dll", "dlss 5/old/nvngx_dlssnr.dll"})
        if (QFileInfo::exists(fi.absoluteFilePath() + "/" + rel)) return fi.absoluteFilePath() + "/" + rel;
    QStringList hits; // e.g. the folder above "mod files"
    const int base = fi.absoluteFilePath().count('/');
    QDirIterator it(fi.absoluteFilePath(), {"nvngx_dlssnr.dll"}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) { const QString p = it.next(); if (p.count('/') - base <= 4) hits << p; }
    std::stable_sort(hits.begin(), hits.end(), [](const QString &a, const QString &b) { return a.contains("/new/") > b.contains("/new/"); });
    return hits.value(0);
}

NgxInstall installNgxDll(const QString &fileOrDir, const QString &ngxDir) {
    NgxInstall r;
    const QString found = findNgxDllIn(fileOrDir);
    if (found.isEmpty()) { r.message = QCoreApplication::translate("NgxDll", "No nvngx_dlssnr.dll there."); return r; }
    const NgxDllInfo info = validateNgxDll(found);
    if (!info.ok) { r.message = QCoreApplication::translate("NgxDll", "This file will not do: ") + info.error; return r; }
    const QString dest = ngxDir + "/nvngx_dlssnr.dll";
    if (QFileInfo(found).canonicalFilePath() != QFileInfo(dest).canonicalFilePath()) {
        QDir().mkpath(ngxDir);
        const QString part = dest + ".part";
        QFile::remove(part);
        if (!QFile::copy(found, part) || (QFile::exists(dest) && !QFile::remove(dest)) || !QFile::rename(part, dest)) {
            QFile::remove(part);
            r.message = QCoreApplication::translate("NgxDll", "Could not copy the DLL to ") + ngxDir + ".";
            return r;
        }
    }
    r.ok = true; r.path = dest;
    r.message = QString(QCoreApplication::translate("NgxDll", "DLSS 5 found (version %1).")).arg(info.version);
    return r;
}

bool isSrDll(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.read(2) != "MZ") return false;
    f.seek(0);
    return f.readAll().contains("NVSDK_NGX_VULKAN_CreateFeature");
}

QString dllFileVersion(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    const QByteArray d = f.readAll();
    // VS_FIXEDFILEINFO: its signature, then its struct version 1.0 (the signature alone also turns up in code)
    const QByteArray sig("\xBD\x04\xEF\xFE\x00\x00\x01\x00", 8);
    const int at = d.lastIndexOf(sig);
    if (at < 0 || at + 16 > d.size()) return {};
    quint32 ms, ls;
    std::memcpy(&ms, d.constData() + at + 8, 4); std::memcpy(&ls, d.constData() + at + 12, 4);
    return QString("%1.%2.%3.%4").arg(ms >> 16).arg(ms & 0xFFFF).arg(ls >> 16).arg(ls & 0xFFFF);
}

QString gitBlobSha1(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash h(QCryptographicHash::Sha1);
    h.addData(QByteArray("blob ") + QByteArray::number(f.size()) + QByteArray(1, '\0'));
    if (!h.addData(&f)) return {};
    return QString::fromLatin1(h.result().toHex());
}

QString dlssFgDir() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/dlssg"; }
