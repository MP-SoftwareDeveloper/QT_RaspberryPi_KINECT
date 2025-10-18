#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <cstring>
#include <unistd.h> // for sleep()

MainWindow *g_mainwindow = nullptr; // global pointer for callback access

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow),
      rgbImage(640, 480, QImage::Format_RGB888)
{
    ui->setupUi(this);
    g_mainwindow = this;

    // Initialize Kinect
    if (freenect_init(&f_ctx, NULL) < 0)
    {
        qDebug() << "Failed to init freenect";
        return;
    }

    if (freenect_open_device(f_ctx, &f_dev, 0) < 0)
    {
        qDebug() << "Could not open Kinect";
        freenect_shutdown(f_ctx);
        return;
    }

    // Configure RGB stream
    freenect_set_video_mode(
        f_dev, freenect_find_video_mode(FREENECT_RESOLUTION_MEDIUM, FREENECT_VIDEO_RGB));
    freenect_set_video_callback(f_dev, rgb_cb);
    freenect_start_video(f_dev);

    // Kinect background event processing loop
    QTimer *freenectTimer = new QTimer(this);
    connect(freenectTimer, &QTimer::timeout, this, [=](){
        freenect_process_events(f_ctx);
    });
    freenectTimer->start(10);

    // Timer to update QLabel display
    videoTimer = new QTimer(this);
    connect(videoTimer, &QTimer::timeout, this, &MainWindow::updateVideo);
    videoTimer->start(30); // ~33 fps

    // Timer to update tilt label every 1 second
    QTimer *angleTimer = new QTimer(this);
    connect(angleTimer, &QTimer::timeout, this,[=](){
        freenect_update_tilt_state(f_dev);
        freenect_raw_tilt_state* state = freenect_get_tilt_state(f_dev);
        double angle = freenect_get_tilt_degs(state);
        ui->labelAngle->setText(QString("Tilt: %1").arg(angle,0,'f',1));
    });
    angleTimer->start(1000); // every 1000 ms
}

MainWindow::~MainWindow()
{
    freenect_stop_video(f_dev);
    freenect_close_device(f_dev);
    freenect_shutdown(f_ctx);
    delete ui;
}

// Callback from freenect thread
void MainWindow::rgb_cb(freenect_device *, void *rgb, uint32_t)
{
    if(!g_mainwindow) return;
    memcpy(g_mainwindow->rgbImage.bits(), rgb, 640 * 480 * 3);

    static int frameCount =0;
    if (++frameCount % 30 ==0)
        qDebug() << "Received frame" << frameCount;
}

// update video in QLabel
void MainWindow::updateVideo()
{
    ui->labelCamera->setPixmap(QPixmap::fromImage(rgbImage));
}
void MainWindow::on_btnUp_clicked()
{
    freenect_set_tilt_degs(f_dev, 20);
    qDebug() << "Kinect moved up";
}


void MainWindow::on_btnDown_clicked()
{
    freenect_set_tilt_degs(f_dev, -20);
    qDebug() << "Kinect moved down";
}


void MainWindow::on_btnLevel_clicked()
{
    freenect_set_tilt_degs(f_dev, 0);
    qDebug() << "Kinect leveled";
}

