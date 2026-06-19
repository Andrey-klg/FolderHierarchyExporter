#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

#include "directoryscanner.h"

/*
 * DirectoryScanner
 *
 * */

DirectoryScanner::DirectoryScanner(QObject *parent)
        : QObject(parent) {
}

int DirectoryScanner::countItems(const QString &path) {
    int count = 0;
    QDirIterator it(path,
                    QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        ++count;
    }
    return count + 1;
}

void DirectoryScanner::scan(const QString &rootPath) {
    QDir root(rootPath);
    if (!root.exists()) {
        emit error(tr("Каталог не существует: %1").arg(rootPath));
        return;
    }

    const QString canonicalRoot = root.canonicalPath();
    const int totalEstimate = countItems(canonicalRoot);

    QVector<DirEntry> entries;
    entries.reserve(totalEstimate);

    DirEntry rootEntry;
    rootEntry.relativePath = QString();
    rootEntry.name = root.dirName();
    if (rootEntry.name.isEmpty()) {
        rootEntry.name = canonicalRoot;
    }
    rootEntry.isDirectory = true;
    rootEntry.depth = 0;
    entries.append(rootEntry);

    int processed = 1;
    emit progress(processed, totalEstimate, rootEntry.name);

    scanRecursive(canonicalRoot, canonicalRoot, 1, entries, processed, totalEstimate);

    emit finished(entries);
}

void DirectoryScanner::scanRecursive(const QString &rootPath, const QString &currentPath, int depth,
                                     QVector<DirEntry> &entries, int &processed, int totalEstimate) {
    QDir dir(currentPath);
    const QFileInfoList items = dir.entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);

    for (const QFileInfo &info : items) {
        DirEntry entry;
        entry.relativePath = QDir(rootPath).relativeFilePath(info.absoluteFilePath());
        entry.name = info.fileName();
        entry.isDirectory = info.isDir();
        entry.depth = depth;
        if (!entry.isDirectory) {
            entry.size = info.size();
        }

        entries.append(entry);
        ++processed;
        emit progress(processed, totalEstimate, entry.name);

        if (entry.isDirectory) {
            scanRecursive(rootPath, info.absoluteFilePath(), depth + 1, entries, processed, totalEstimate);
        }
    }
}
