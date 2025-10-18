#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QImage>
#include <QTimer>
#include <libfreenect.h>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    static void rgb_cb(freenect_device *dev, void *rgb, uint32_t timestamp);

private slots:

    void updateVideo();

    void on_btnUp_clicked();

    void on_btnDown_clicked();

    void on_btnLevel_clicked();

private:
    Ui::MainWindow *ui;
    freenect_context *f_ctx;
    freenect_device *f_dev;
    QImage rgbImage;
    QTimer *videoTimer;
};
#endif // MAINWINDOW_H
