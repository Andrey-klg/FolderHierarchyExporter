#include <QDesktopServices>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

#include "mainwindow.h"
#include "directoryscanner.h"
#include "direntry.h"
#include "exportworker.h"
#include "converter.h"

/*
 * MainWindow
 *
 * */

MainWindow::MainWindow(QWidget *parent)
        : QMainWindow(parent) {
    setWindowTitle(tr("Экспорт иерархии каталога"));
    resize(900, 650);

    auto *central = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);

    auto *inputGroup = new QGroupBox(tr("Параметры"), central);
    auto *formLayout = new QFormLayout(inputGroup);

    auto *dirRow = new QWidget(inputGroup);
    auto *dirLayout = new QHBoxLayout(dirRow);
    dirLayout->setContentsMargins(0, 0, 0, 0);

    m_directoryEdit = new QLineEdit(dirRow);
    m_directoryEdit->setPlaceholderText(tr("Выберите каталог для анализа..."));
    m_browseDirButton = new QPushButton(tr("Обзор..."), dirRow);
    m_browseDirButton->setIcon(QIcon(QPixmap(":/icons/folder.png")));
    dirLayout->addWidget(m_directoryEdit);
    dirLayout->addWidget(m_browseDirButton);
    formLayout->addRow(tr("Каталог:"), dirRow);

    auto *outputRow = new QWidget(inputGroup);
    auto *outputLayout = new QHBoxLayout(outputRow);
    outputLayout->setContentsMargins(0, 0, 0, 0);

    m_outputFileEdit = new QLineEdit(outputRow);
    m_outputFileEdit->setPlaceholderText(tr("directory_structure.txt"));
    m_outputFileEdit->setText(QStringLiteral("directory_structure.txt"));
    m_browseOutputButton = new QPushButton(tr("Сохранить как..."), outputRow);
    outputLayout->addWidget(m_outputFileEdit);
    outputLayout->addWidget(m_browseOutputButton);
    formLayout->addRow(tr("Имя файла экспорта:"), outputRow);

    // Параметры экспорта
    QGroupBox *exportParams = new QGroupBox(QString("Параметры экспорта"), inputGroup);
    QHBoxLayout *groupBoxExportLayout = new QHBoxLayout(exportParams);
    nodeType_ = new QCheckBox(QString("Отображать тип (папка/файл)"));
    nodeType_->setChecked(true);
    nodeSize_ = new QCheckBox(QString("Вывод размера файла"));
    nodeSize_->setChecked(true);
    fullPath_ = new QCheckBox(QString("Показывать относительный путь"));
    fullPath_->setChecked(true);

    groupBoxExportLayout->addWidget(nodeType_);
    groupBoxExportLayout->addWidget(nodeSize_);
    groupBoxExportLayout->addWidget(fullPath_);

    formLayout->addRow(exportParams);

    mainLayout->addWidget(inputGroup);

    auto *buttonRow = new QHBoxLayout();
    m_scanButton = new QPushButton(tr("Сканировать каталог"), central);
    m_scanButton->setIcon(QIcon(QPixmap(":/icons/search.png")));
    m_exportButton = new QPushButton(tr("Экспорт в TXT"), central);
    m_exportButton->setIcon(QIcon(QPixmap(":/icons/export.png")));
    m_exportButton->setEnabled(false);
    buttonRow->addWidget(m_scanButton);
    buttonRow->addWidget(m_exportButton);
    buttonRow->addStretch();
    mainLayout->addLayout(buttonRow);

    auto *treeGroup = new QGroupBox(tr("Архитектура каталога"), central);
    auto *treeLayout = new QVBoxLayout(treeGroup);
    m_treeWidget = new QTreeWidget(treeGroup);
    m_treeWidget->setHeaderLabels({tr("Имя"), tr("Тип"), tr("Размер"), tr("Относительный путь")});
    m_treeWidget->setAlternatingRowColors(true);
    m_treeWidget->setRootIsDecorated(true);
    treeLayout->addWidget(m_treeWidget);
    mainLayout->addWidget(treeGroup, 1);

    m_progressBar = new QProgressBar(central);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    mainLayout->addWidget(m_progressBar);

    m_statusLabel = new QLabel(tr("Готово к работе"), central);
    mainLayout->addWidget(m_statusLabel);

    setCentralWidget(central);

    connect(m_browseDirButton, &QPushButton::clicked, this, &MainWindow::browseDirectory);
    connect(m_browseOutputButton, &QPushButton::clicked, this, &MainWindow::browseOutputFile);
    connect(m_scanButton, &QPushButton::clicked, this, &MainWindow::startScan);
    connect(m_exportButton, &QPushButton::clicked, this, &MainWindow::startExport);

    m_scanThread = new QThread(this);
    m_scanner = new DirectoryScanner();
    m_scanner->moveToThread(m_scanThread);
    connect(m_scanThread, &QThread::finished, m_scanner, &QObject::deleteLater);
    connect(this, &MainWindow::destroyed, m_scanThread, &QThread::quit);
    connect(m_scanner, &DirectoryScanner::progress, this, &MainWindow::onScanProgress);
    connect(m_scanner, &DirectoryScanner::finished, this, &MainWindow::onScanFinished);
    connect(m_scanner, &DirectoryScanner::error, this, &MainWindow::onScanError);
    m_scanThread->start();

    m_exportThread = new QThread(this);
    m_exporter = new ExportWorker();
    m_exporter->moveToThread(m_exportThread);
    connect(m_exportThread, &QThread::finished, m_exporter, &QObject::deleteLater);
    connect(m_exporter, &ExportWorker::progress, this, &MainWindow::onExportProgress);
    connect(m_exporter, &ExportWorker::finished, this, &MainWindow::onExportFinished);
    m_exportThread->start();
}

MainWindow::~MainWindow() {
    if (m_scanThread) {
        m_scanThread->quit();
        m_scanThread->wait();
    }
    if (m_exportThread) {
        m_exportThread->quit();
        m_exportThread->wait();
    }
}

void MainWindow::browseDirectory() {
    const QString path = QFileDialog::getExistingDirectory(
        this,
        tr("Выбор каталога"),
        m_directoryEdit->text().isEmpty() ? QDir::homePath() : m_directoryEdit->text());

    if (!path.isEmpty()) {
        m_directoryEdit->setText(path);
    }
}

void MainWindow::browseOutputFile() {
    const QString path = QFileDialog::getSaveFileName(
        this,
        tr("Сохранить экспорт"),
        m_outputFileEdit->text().isEmpty()
            ? QDir::homePath() + QStringLiteral("/directory_structure.txt")
            : m_outputFileEdit->text(),
        tr("Текстовые файлы (*.txt);;Все файлы (*.*)"));

    if (!path.isEmpty()) {
        m_outputFileEdit->setText(path);
    }
}

QString MainWindow::resolveOutputPath() const {
    QString path = m_outputFileEdit->text().trimmed();
    if (path.isEmpty()) {
        path = QStringLiteral("directory_structure.txt");
    }

    if (!path.contains(QLatin1Char('/')) && !path.contains(QLatin1Char('\\'))) {
        const QString baseDir = m_directoryEdit->text().trimmed();
        if (!baseDir.isEmpty()) {
            path = QDir(baseDir).filePath(path);
        }
    }

    if (!path.endsWith(QStringLiteral(".txt"), Qt::CaseInsensitive)) {
        path += QStringLiteral(".txt");
    }

    return path;
}

void MainWindow::setUiBusy(bool busy) {
    m_browseDirButton->setEnabled(!busy);
    m_browseOutputButton->setEnabled(!busy);
    m_scanButton->setEnabled(!busy);
    m_exportButton->setEnabled(!busy && !m_entries.isEmpty());
    m_directoryEdit->setEnabled(!busy);
    m_outputFileEdit->setEnabled(!busy);
}

void MainWindow::startScan() {
    const QString path = m_directoryEdit->text().trimmed();
    if (path.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Укажите каталог для сканирования."));
        return;
    }

    this->setCursor(Qt::WaitCursor);

    m_entries.clear();
    m_treeWidget->clear();
    m_exportButton->setEnabled(false);
    setUiBusy(true);
    m_progressBar->setValue(0);
    m_statusLabel->setText(tr("Сканирование..."));

    QMetaObject::invokeMethod(m_scanner, "scan", Qt::QueuedConnection,
                              Q_ARG(QString, path));
}

void MainWindow::startExport() {
    if (m_entries.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Сначала выполните сканирование каталога."));
        return;
    }

    this->setCursor(Qt::WaitCursor);

    const QString &outputPath = resolveOutputPath();
    const QString &rootPath = m_directoryEdit->text().trimmed();

    setUiBusy(true);
    m_progressBar->setValue(0);
    m_statusLabel->setText(tr("Экспорт в файл..."));

    ExportOptions options(nodeType_->isChecked(), nodeSize_->isChecked(), fullPath_->isChecked());

    QMetaObject::invokeMethod(m_exporter, "exportToFile", Qt::QueuedConnection,
                              Q_ARG(QString, rootPath),
                              Q_ARG(QString, outputPath),
                              Q_ARG(QVector<DirEntry>, m_entries),
                              Q_ARG(ExportOptions, options));
}

void MainWindow::onScanProgress(int current, int total, const QString &currentItem) {
    if (total > 0) {
        m_progressBar->setMaximum(total);
        m_progressBar->setValue(current);
    }
    m_statusLabel->setText(tr("Сканирование: %1 (%2 / %3)")
                               .arg(currentItem)
                               .arg(current)
                               .arg(total));
}

void MainWindow::populateTree(const QVector<DirEntry> &entries) {
    m_treeWidget->clear();
    if (entries.isEmpty()) {
        return;
    }

    QVector<QTreeWidgetItem *> stack;
    stack.reserve(32);

    for (const DirEntry &entry : entries) {
        auto *item = new QTreeWidgetItem();
        item->setText(0, entry.name);
        item->setText(1, entry.isDirectory ? tr("Папка") : tr("Файл"));
        item->setText(2, entry.isDirectory ? QStringLiteral("-") : formatBytes(entry.size));
        item->setText(3, entry.relativePath);

        if (entry.depth == 0) {
            m_treeWidget->addTopLevelItem(item);
        } else {
            const int parentIndex = entry.depth - 1;
            if (parentIndex < stack.size() && stack.at(parentIndex) != nullptr) {
                stack.at(parentIndex)->addChild(item);
            } else {
                m_treeWidget->addTopLevelItem(item);
            }
        }

        if (stack.size() <= entry.depth) {
            stack.resize(entry.depth + 1);
        }
        stack[entry.depth] = item;
    }

    m_treeWidget->expandToDepth(1);
}

void MainWindow::onScanFinished(const QVector<DirEntry> &entries) {
    m_entries = entries;
    populateTree(entries);
    setUiBusy(false);
    m_exportButton->setEnabled(!entries.isEmpty());
    m_progressBar->setValue(m_progressBar->maximum());
    m_statusLabel->setText(tr("Сканирование завершено. Найдено элементов: %1").arg(entries.size()));

    this->setCursor(Qt::ArrowCursor);
}

void MainWindow::onScanError(const QString &message) {
    setUiBusy(false);
    m_progressBar->setValue(0);
    m_statusLabel->setText(message);

    this->setCursor(Qt::ArrowCursor);

    QMessageBox::critical(this, tr("Ошибка сканирования"), message);
}

void MainWindow::onExportProgress(int current, int total) {
    if (total > 0) {
        m_progressBar->setMaximum(total);
        m_progressBar->setValue(current);
    }
    m_statusLabel->setText(tr("Экспорт: %1 / %2").arg(current).arg(total));
}

void MainWindow::onExportFinished(bool success, const QString &message, const QString &path) {
    setUiBusy(false);
    if (success) {
        m_progressBar->setValue(m_progressBar->maximum());
        m_statusLabel->setText(message);

        QMessageBox box(QMessageBox::Information, tr("Экспорт"), message, QMessageBox::Close | QMessageBox::Open, this);
        box.setButtonText(QMessageBox::Close, "Закрыть");
        box.setButtonText(QMessageBox::Open, "Открыть файл");
        box.setDefaultButton(QMessageBox::Open);

        if (box.exec() == QMessageBox::Open) {
            QDesktopServices::openUrl(path);
        }
    } else {
        m_progressBar->setValue(0);
        m_statusLabel->setText(message);
        QMessageBox::critical(this, tr("Ошибка экспорта"), message);
    }

    this->setCursor(Qt::ArrowCursor);
}
