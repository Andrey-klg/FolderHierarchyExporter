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

#endif // DIRENTRY_H
