#ifndef EXPORTWORKER_H
#define EXPORTWORKER_H

#include <QObject>
#include <QVector>

#include "direntry.h"

/*
 * ExportWorker
 *
 * */

class ExportWorker : public QObject {
Q_OBJECT
public:
    explicit ExportWorker(QObject *parent = nullptr);

public slots:
    void exportToFile(const QString &rootPath,
                      const QString &outputFilePath,
                      const QVector<DirEntry> &entries,
                      const ExportOptions options);

signals:
    void progress(int current, int total);
    void finished(bool success, const QString &message, const QString &path);

private:
    QString makeTreePrefix(int depth, bool isLast, const QVector<bool> &lastFlags) const;
};

#endif // EXPORTWORKER_H
