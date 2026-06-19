#ifndef DIRECTORYSCANNER_H
#define DIRECTORYSCANNER_H

#include <QObject>
#include <QVector>

#include "direntry.h"

/*
 * DirectoryScanner
 *
 * */

class DirectoryScanner : public QObject {
Q_OBJECT
public:
    explicit DirectoryScanner(QObject *parent = nullptr);

public slots:
    void scan(const QString &rootPath);

signals:
    void progress(int current, int total, const QString &currentItem);
    void finished(const QVector<DirEntry> &entries);
    void error(const QString &message);

private:
    void scanRecursive(const QString &rootPath, const QString &currentPath, int depth,
                       QVector<DirEntry> &entries, int &processed, int totalEstimate);

    int countItems(const QString &path);
};

#endif // DIRECTORYSCANNER_H
