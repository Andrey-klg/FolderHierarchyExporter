#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QCheckBox>
#include <QMainWindow>
#include <QThread>
#include <QVector>

#include "direntry.h"

class QLineEdit;
class QPushButton;
class QTreeWidget;
class QProgressBar;
class QLabel;
class DirectoryScanner;
class ExportWorker;

/*
 * MainWindow
 *
 * */

class MainWindow : public QMainWindow {
Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void browseDirectory();
    void browseOutputFile();
    void startScan();
    void startExport();
    void onScanProgress(int current, int total, const QString &currentItem);
    void onScanFinished(const QVector<DirEntry> &entries);
    void onScanError(const QString &message);
    void onExportProgress(int current, int total);
    void onExportFinished(bool success, const QString &message, const QString &path);

private:
    void setUiBusy(bool busy);
    void populateTree(const QVector<DirEntry> &entries);

    QString resolveOutputPath() const;

private:
    QLineEdit *m_directoryEdit = nullptr;
    QLineEdit *m_outputFileEdit = nullptr;
    QPushButton *m_browseDirButton = nullptr;
    QPushButton *m_browseOutputButton = nullptr;
    QPushButton *m_scanButton = nullptr;
    QPushButton *m_exportButton = nullptr;
    QTreeWidget *m_treeWidget = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QLabel *m_statusLabel = nullptr;

    QCheckBox *nodeType_ = nullptr;
    QCheckBox *nodeSize_ = nullptr;
    QCheckBox *fullPath_ = nullptr;

    QVector<DirEntry> m_entries;

    QThread *m_scanThread = nullptr;
    DirectoryScanner *m_scanner = nullptr;

    QThread *m_exportThread = nullptr;
    ExportWorker *m_exporter = nullptr;
};

#endif // MAINWINDOW_H
