#ifndef DIRENTRY_H
#define DIRENTRY_H

#include <QString>

struct DirEntry {
    QString relativePath;
    QString name;
    bool isDirectory = false;
    int depth = 0;
    qint64 size = 0;
};

struct ExportOptions {
    ExportOptions(bool showType, bool showSize, bool showFullPath)
        : showType_(showType), showSize_(showSize), showFullPath_(showFullPath) {}
    ExportOptions() : ExportOptions(true, true, true) {}

    bool showType_;
    bool showSize_;
    bool showFullPath_;
};

#endif // DIRENTRY_H
