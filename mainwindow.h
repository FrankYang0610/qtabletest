#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPointer>
#include <QTableWidget>
#include <QLabel>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void newFile();
    void openFile();
    bool saveFile();
    bool saveFileAs();
    void onCellChanged(int row, int column);

private:
    void setupUi();
    void setupMenus();
    void updateHeaders();
    void updateCharCount();
    bool maybeSave();
    bool loadCSV(const QString &filePath);
    bool saveCSV(const QString &filePath);
    void setCurrentFile(const QString &filePath);
    void markModified(bool m = true);

private:
    QPointer<QTableWidget> table_;
    QPointer<QLabel> statusLabel_;

    QString currentFile_;
    bool modified_ = false;

    // Default table size
    int defaultRows_ = 50;
    int defaultCols_ = 20;
};
#endif // MAINWINDOW_H
