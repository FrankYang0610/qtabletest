#include "mainwindow.h"
#include "csvutil.h"

#include <QTableWidget>
#include <QTableWidgetItem>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolbar>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QFileInfo>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
    setupMenus();
    newFile();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi() {
    table_ = new QTableWidget(this);
    table_->setRowCount(defaultRows_);
    table_->setColumnCount(defaultCols_);
    table_->setEditTriggers(QAbstractItemView::AllEditTriggers);
    table_->setAlternatingRowColors(true);
    setCentralWidget(table_);

    connect(table_, &QTableWidget::cellChanged,
            this, &MainWindow::onCellChanged);

    statusLabel_ = new QLabel(this);
    statusBar()->addPermanentWidget(statusLabel_, 1);
    updateHeaders();
    updateCharCount();

    resize(1000, 700);
}

void MainWindow::setupMenus() {
    auto fileMenu = menuBar()->addMenu(tr("File"));

    auto actNew = fileMenu->addAction(tr("New"));
    actNew->setShortcut(QKeySequence::New);
    connect(actNew, &QAction::triggered, this, &MainWindow::newFile);

    auto actOpen = fileMenu->addAction(tr("Open"));
    actOpen->setShortcut(QKeySequence::Open);
    connect(actOpen, &QAction::triggered, this, &MainWindow::openFile);

    fileMenu->addSeparator();

    auto actSave = fileMenu->addAction(tr("Save"));
    actSave->setShortcut(QKeySequence::Save);
    connect(actSave, &QAction::triggered, this, &MainWindow::saveFile);

    auto actSaveAs = fileMenu->addAction(tr("Save As"));
    actSaveAs->setShortcut(QKeySequence::SaveAs);
    connect(actSaveAs, &QAction::triggered, this, &MainWindow::saveFileAs);

    QToolBar *toolbar = addToolBar(tr("File"));
    toolbar->addAction(actNew);
    toolbar->addAction(actOpen);
    toolbar->addAction(actSave);
    toolbar->addAction(actSaveAs);
    toolbar->setIconSize(QSize(32, 32));
}

void MainWindow::updateHeaders() {
    // Column header 1..N
    QStringList hLabels;
    hLabels.reserve(table_->columnCount());
    for (int c = 1; c <= table_->columnCount(); ++c)
        hLabels << QString::number(c);
    table_->setHorizontalHeaderLabels(hLabels);

    // Row header 1..N
    QStringList vLabels;
    vLabels.reserve(table_->rowCount());
    for (int r = 1; r <= table_->rowCount(); ++r)
        vLabels << QString::number(r);
    table_->setVerticalHeaderLabels(vLabels);
}

void MainWindow::updateCharCount() {
    qint64 total = 0;
    const int rows = table_->rowCount();
    const int cols = table_->columnCount();
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            auto *it = table_->item(r, c);
            if (it)
                total += it->text().size();
        }
    }
    statusLabel_->setText(tr("Word count: %1").arg(total));
}

void MainWindow::onCellChanged(int, int) {
    markModified(true);
    updateCharCount();
}

void MainWindow::markModified(bool m) {
    if (modified_ == m) return;
    modified_ = m;

    QString title = currentFile_.isEmpty()
                        ? tr("Untitled - qtabletest")
                        : QFileInfo(currentFile_).fileName() + tr(" - qtabletest");

    if (modified_) title.prepend("* ");
    setWindowTitle(title);
}

void MainWindow::setCurrentFile(const QString &filePath) {
    currentFile_ = filePath;
    markModified(false);
}

void MainWindow::newFile() {
    if (!maybeSave()) return;

    table_->clear();
    table_->setRowCount(defaultRows_);
    table_->setColumnCount(defaultCols_);
    updateHeaders();
    updateCharCount();
    setCurrentFile(QString());
}

void MainWindow::openFile() {
    if (!maybeSave()) return;

    QString path = QFileDialog::getOpenFileName(
        this, tr("Open CSV File"),
        QString(),
        tr("CSV File (*.csv);;All Files (*.*)")
        );
    if (path.isEmpty()) return;

    if (!loadCSV(path)) {
        QMessageBox::warning(this, tr("Open file failed."),
                             tr("Cannot open or resolve file: \n%1").arg(path));
        return;
    }
    setCurrentFile(path);
}

bool MainWindow::saveFile() {
    if (currentFile_.isEmpty())
        return saveFileAs();
    if (!saveCSV(currentFile_)) {
        QMessageBox::warning(this, tr("Save file failed"),
                             tr("Cannot write file: \n%1").arg(currentFile_));
        return false;
    }
    markModified(false);
    return true;
}

bool MainWindow::saveFileAs() {
    QString path = QFileDialog::getSaveFileName(
        this, tr("Save As"),
        currentFile_.isEmpty() ? "untitled.csv" : currentFile_,
        tr("CSV File (*.csv);;All Files (*.*)")
        );
    if (path.isEmpty()) return false;

    if (!path.endsWith(".csv", Qt::CaseInsensitive))
        path += ".csv";

    if (!saveCSV(path)) {
        QMessageBox::warning(this, tr("Save file failed"),
                             tr("Cannot write file: \n%1").arg(path));
        return false;
    }
    setCurrentFile(path);
    return true;
}

bool MainWindow::maybeSave() {
    if (!modified_) return true;
    auto ret = QMessageBox::question(
        this, tr("Unsaved changes"),
        tr("There are unsaved changes. Would you like to save them?"),
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
        QMessageBox::Yes
        );
    if (ret == QMessageBox::Yes)  return saveFile();
    if (ret == QMessageBox::No)   return true;
    return false; // Cancel
}

bool MainWindow::loadCSV(const QString &filePath) {
    std::vector<std::vector<QString>> rows;
    if (!CSVUtil::readCSV(filePath, rows)) return false;

    // Max columns
    int maxCols = 0;
    for (const auto &row : rows)
        if (static_cast<int>(row.size()) > maxCols)
            maxCols = static_cast<int>(row.size());

    if (rows.empty()) {
        table_->clear();
        table_->setRowCount(defaultRows_);
        table_->setColumnCount(defaultCols_);
        updateHeaders();
        updateCharCount();
        return true;
    }

    table_->clear();
    table_->setRowCount(static_cast<int>(rows.size()));
    table_->setColumnCount(maxCols);

    for (int r = 0; r < static_cast<int>(rows.size()); ++r) {
        const auto &row = rows[static_cast<size_t>(r)];
        for (int c = 0; c < static_cast<int>(row.size()); ++c) {
            auto *item = new QTableWidgetItem(row[static_cast<size_t>(c)]);
            table_->setItem(r, c, item);
        }
    }

    updateHeaders();
    updateCharCount();
    return true;
}

bool MainWindow::saveCSV(const QString &filePath) {
    const int rows = table_->rowCount();
    const int cols = table_->columnCount();

    std::vector<std::vector<QString>> data(rows, std::vector<QString>(cols));
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            QTableWidgetItem *it = table_->item(r, c);
            data[static_cast<size_t>(r)][static_cast<size_t>(c)] = it ? it->text() : QString();
        }
    }
    return CSVUtil::writeCSV(filePath, data);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (maybeSave()) {
        event->accept();
    } else {
        event->ignore();
    }
}
