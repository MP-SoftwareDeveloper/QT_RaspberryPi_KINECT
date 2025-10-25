#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QImage>
#include <QTimer>
#include <libfreenect.h>
#include <gpiod.h>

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

    void toggleLed(int idx);

    void on_btnLED1_clicked();

    void on_btnLED2_clicked();

    void on_btnLED3_clicked();

    void on_btnLED4_clicked();

private:
    Ui::MainWindow *ui;
    freenect_context *f_ctx;
    freenect_device *f_dev;
    QImage rgbImage;
    QTimer *videoTimer;

    gpiod_chip *chip;
    gpiod_line *leds[4]; //GPIO14,15,18,23

    int blinkCounts[4] = {0,0,0,0};
    QTimer *blinkTimers[4]; // one timer per LED
};
#endif // MAINWINDOW_H
