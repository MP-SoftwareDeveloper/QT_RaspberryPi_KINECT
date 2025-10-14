#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QTimer>
#include <QDebug>
#include <unistd.h> // for sleep()

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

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
    freenect_close_device(f_dev);
    freenect_shutdown(f_ctx);
    delete ui;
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

