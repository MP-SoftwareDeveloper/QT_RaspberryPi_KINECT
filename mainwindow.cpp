#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <cstring>
#include <QTimer>
#include <unistd.h> // for sleep()
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

MainWindow *g_mainwindow = nullptr; // global pointer for callback access

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow),
      rgbImage(640, 480, QImage::Format_RGB888)
{
    ui->setupUi(this);
    g_mainwindow = this;

    // Open GPIO chip
    chip = gpiod_chip_open_by_name("gpiochip0");
    if(!chip) qDebug() << "Failed to open gpiochip0";

    // Initialize LEDs
    int pins[4] = {14, 15, 18, 23};
    for(int i=0;i<4;i++)
    {
        leds[i] = gpiod_chip_get_line(chip, pins[i]);
        if(gpiod_line_request_output(leds[i], "q_led", 0) < 0)
            qDebug() << "Failed to request line" << pins[i];

    }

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

    for(int i = 0; i < 4; i++)
    {
        blinkTimers[i] = new QTimer(this);
        blinkCounts[i] = 0;

        connect(blinkTimers[i], &QTimer::timeout, this,
        [=]()
        {
            if(blinkCounts[i] > 0)
            {
                toggleLed(i);
                blinkCounts[i]--;
            }
            else
            {
                blinkTimers[i]->stop();
            }
        });
    }
}

MainWindow::~MainWindow()
{
    freenect_stop_video(f_dev);
    freenect_close_device(f_dev);
    freenect_shutdown(f_ctx);

    for(int i=0;i<4;i++) gpiod_line_release(leds[i]);
    gpiod_chip_close(chip);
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
    // Step 1: Convert QImage -> cv::Mat
       cv::Mat matFrame(rgbImage.height(), rgbImage.width(), CV_8UC3,
                        const_cast<uchar*>(rgbImage.bits()), rgbImage.bytesPerLine());
       cv::cvtColor(matFrame, matFrame, cv::COLOR_RGB2BGR);

       // Step 2: Ball tracking (example: red ball)
       cv::Mat hsv;
       cv::cvtColor(matFrame, hsv, cv::COLOR_BGR2HSV);

       cv::Scalar lower_red1(0, 120, 70);
       cv::Scalar upper_red1(10, 255, 255);
       cv::Scalar lower_red2(170, 120, 70);
       cv::Scalar upper_red2(180, 255, 255);

       cv::Mat mask1, mask2;
       cv::inRange(hsv, lower_red1, upper_red1, mask1);
       cv::inRange(hsv, lower_red2, upper_red2, mask2);
       cv::Mat mask = mask1 | mask2;

       cv::erode(mask, mask, cv::Mat(), cv::Point(-1,-1), 2);
       cv::dilate(mask, mask, cv::Mat(), cv::Point(-1,-1), 2);

       std::vector<std::vector<cv::Point>> contours;
       cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

       if (!contours.empty())
       {
           // find largest contour
           size_t largest = 0;
           double maxArea = 0;
           for (size_t i = 0; i < contours.size(); i++)
           {
               double area = cv::contourArea(contours[i]);
               if (area > maxArea)
               {
                   maxArea = area;
                   largest = i;
               }
           }

           // Draw a circle around the ball
           cv::Moments M = cv::moments(contours[largest]);
           int cx = int(M.m10 / M.m00);
           int cy = int(M.m01 / M.m00);
           cv::circle(matFrame, cv::Point(cx, cy), 20, cv::Scalar(0, 255, 0), 3);
       }

       // Step 3: Convert back to QImage and display
       cv::cvtColor(matFrame, matFrame, cv::COLOR_BGR2RGB);
       QImage processedImg(matFrame.data, matFrame.cols, matFrame.rows, matFrame.step, QImage::Format_RGB888);
       ui->labelCamera->setPixmap(QPixmap::fromImage(processedImg));}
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

void MainWindow::toggleLed(int idx)
{
    int val = gpiod_line_get_value(leds[idx]);
    gpiod_line_set_value(leds[idx], !val);
}

void MainWindow::on_btnLED1_clicked()
{
    // Blink 10 times (20 toggles) using your toggleLed()
    blinkCounts[0] = 20;     // 10 ON/OFF cycles
    blinkTimers[0]->start(200); // 200 ms interval
}


void MainWindow::on_btnLED2_clicked()
{
    // Blink 10 times (20 toggles) using your toggleLed()
    blinkCounts[1] = 20;     // 10 ON/OFF cycles
    blinkTimers[1]->start(150); // 200 ms interval

}


void MainWindow::on_btnLED3_clicked()
{
    // Blink 10 times (20 toggles) using your toggleLed()
    blinkCounts[2] = 20;     // 10 ON/OFF cycles
    blinkTimers[2]->start(100); // 200 ms interval
}


void MainWindow::on_btnLED4_clicked()
{
    // Blink 10 times (20 toggles) using your toggleLed()
    blinkCounts[3] = 20;     // 10 ON/OFF cycles
    blinkTimers[3]->start(50); // 200 ms interval
}

