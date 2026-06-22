#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTextStream>

#include "converter.h"
#include "exportworker.h"

/*
 * ExportWorker
 *
 * */

ExportWorker::ExportWorker(QObject *parent)
        : QObject(parent) {
}

QString ExportWorker::makeTreePrefix(int depth, bool isLast, const QVector<bool> &lastFlags) const {
    if (depth == 0) {
        return QString();
    }

    QString prefix;
    for (int i = 0; i < depth - 1; ++i) {
        prefix += lastFlags.value(i) ? QStringLiteral("    ") : QStringLiteral("|   ");
    }
    prefix += isLast ? QStringLiteral("`-- ") : QStringLiteral("|-- ");
    return prefix;
}

void ExportWorker::exportToFile(const QString &rootPath, const QString &outputFilePath, const QVector<DirEntry> &entries,
                                const ExportOptions options) {
    if (entries.isEmpty()) {
        emit finished(false, tr("Нет данных для экспорта. Сначала выполните сканирование."), outputFilePath);
        return;
    }

    QFile file(outputFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit finished(false, tr("Не удалось создать файл: %1").arg(outputFilePath), outputFilePath);
        return;
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");

    out << tr("Архитектура каталога") << "\n";
    out << tr("Корневой путь: %1").arg(QDir(rootPath).canonicalPath()) << "\n";
    out << tr("Дата экспорта: %1").arg(QDateTime::currentDateTime().toString("dd.MM.yyyy hh:mm:ss")) << "\n";
    out << QString(60, QChar('=')) << "\n\n";

    const int total = entries.size();
    QVector<bool> lastFlags;
    lastFlags.reserve(32);

    for (int i = 0; i < total; ++i) {
        const DirEntry &entry = entries.at(i);
        const bool isLast = (i + 1 == total)
            || entries.at(i + 1).depth <= entry.depth;

        while (lastFlags.size() > entry.depth) {
            lastFlags.removeLast();
        }
        if (lastFlags.size() == static_cast<int>(entry.depth)) {
            lastFlags.append(isLast);
        } else if (!lastFlags.isEmpty()) {
            lastFlags.last() = isLast;
        }

        const QString prefix = makeTreePrefix(entry.depth, isLast, lastFlags);

        QString typeLabel = entry.isDirectory ? tr("[Папка]") : tr("[Файл]");
        if (!options.showType_) {
            typeLabel = "";
        }

        QString line = prefix + entry.name + QLatin1String("  ") + typeLabel;

        if (!entry.isDirectory && options.showSize_) {
            line += QLatin1String("  (") + formatBytes(entry.size) + QLatin1Char(')');
        }
        if (!entry.relativePath.isEmpty() && options.showFullPath_) {
            line += QLatin1String("  [") + entry.relativePath + QLatin1Char(']');
        }

        out << line << "\n";
        emit progress(i + 1, total);
    }

    file.close();
    emit finished(true, tr("Экспорт завершён: %1").arg(outputFilePath), outputFilePath);
}
