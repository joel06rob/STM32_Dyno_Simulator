#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QChart>
#include <QChartView>
#include <QLineSeries>
#include <QValueAxis>
#include <QPainter>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    //=============================
    //TEST: Serial port
    serial = new QSerialPort(this);

    //Serial configs
    serial->setPortName("/dev/tty.usbmodem103");
    serial->setBaudRate(QSerialPort::Baud115200);
    serial->setDataBits(QSerialPort::Data8);
    serial->setParity(QSerialPort::NoParity);
    serial->setStopBits(QSerialPort::OneStop);
    serial->setFlowControl(QSerialPort::NoFlowControl);

    //Serial connect readyRead - Whenever serial emits a read signal call the readSerialData() on this MainWindow
    connect(serial, &QSerialPort::readyRead, this, &MainWindow::readSerialData);

    //Open serial port
    if (serial->open(QIODevice::ReadOnly)){

        qDebug() << "Serial port open!";

    }
    else{

        qDebug() << "Serial port error!" << serial->errorString();

    }


    //TODO: Add LIVE TELEMETRY Graph

    //TESTING DYNO GRAPH
    //=============================
    //Create Torque series

    torqueSeries = new QLineSeries();
    torqueSeries->setName("Torque (Nm)");
    torqueSeries->setColor(QColor(59, 130, 246));

    //Create BHP series

    bhpSeries = new QLineSeries();
    bhpSeries->setName("Power (BHP)");
    bhpSeries->setColor(QColor(239, 68, 68));

    //Create QChart

    QChart *chart = new QChart();

    chart->addSeries(torqueSeries);
    chart->addSeries(bhpSeries);

    //Create X axis (RPM)

    QValueAxis *axisX = new QValueAxis();

    axisX->setRange(0, 8000);
    axisX->setTitleText("Engine RPM");
    axisX->setLabelFormat("%d");

    //Create Y axis (Torque and BHP)

    QValueAxis *axisY = new QValueAxis();

    axisY->setRange(0, 700);
    axisY->setTitleText("Torque (Nm) / Power (BHP)");

    //Add axes to chart

    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);

    //Attach both series to the axes

    torqueSeries->attachAxis(axisX);
    torqueSeries->attachAxis(axisY);

    bhpSeries->attachAxis(axisX);
    bhpSeries->attachAxis(axisY);


    chart->setTheme(QChart::ChartThemeDark);
    chart->setTitle("Engine Performance");
    chart->setBackgroundBrush(QColor(38, 38, 38));
    chart->setTitleBrush(QColor(255, 255, 255));

    torqueSeries->setColor(QColor(59, 130, 246));
    bhpSeries->setColor(QColor(239, 68, 68));

    //Display QChart on window

    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);

    //Layout for chartContainer

    QVBoxLayout *chartLayout = new QVBoxLayout(ui->chartContainer);

    chartLayout->addWidget(chartView);



}

void MainWindow::readSerialData()
{
    //Add received bytes to buffer
    serialBuffer.append(serial->readAll());

    //Loop through received bytes - splitting on new line character (end of msg)
    while (serialBuffer.contains('\n')){

        int newlineIndex = serialBuffer.indexOf('\n');

        //Get the full message from start to new line char
        QByteArray line = serialBuffer.left(newlineIndex);

        //Remove extracted msg
        serialBuffer.remove(0, newlineIndex + 1);

        //Store the full message line as a string
        QString msg = QString::fromUtf8(line).trimmed();

        //qDebug().noquote() << "Received: " << msg;

        //Extract each data value from msg
        QStringList parts = msg.split(',');

        if (parts.size() != 5){
            qDebug() << "Invalid telemetry message:" << msg;
            continue;
        }

        //Extract each individual data piece

        int throttleData = parts[0].section('=', 1, 1).toInt();
        int rpmData = parts[1].section('=', 1, 1).toInt();
        int tempData = parts[2].section('=', 1, 1).toInt();
        int torqueData = parts[3].section('=', 1, 1).toInt();
        int bhpData = parts[4].section('=', 1, 1).toInt();


        qDebug() << "Throttle: " << throttleData;
        qDebug() << "RPM: " << rpmData;
        qDebug() << "Temp: " << tempData;
        qDebug() << "Torque: " << torqueData;
        qDebug() << "BHP: " << bhpData;

        //Update data labels

        ui->rpmLabel->setText(QString::number(rpmData));
        ui->tempLabel->setText(QString::number(tempData));
        ui->powerLabel->setText(QString::number(bhpData));


        //Update graph

        torqueSeries->append(rpmData, torqueData);
        bhpSeries->append(rpmData ,bhpData);
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}