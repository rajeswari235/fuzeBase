#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QMessageBox>
#include <QDateTime>
#include <serialporthandler.h>
#include <QTimer>
#include <QElapsedTimer>
#include <QStandardPaths>
#include <QDir>
#include <QFuture>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrent>
#include "qcustomplot.h"

#include "xlsxdocument.h"
#include "xlsxworksheet.h"


QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class serialPortHandler;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void refreshPorts();

    //For Saving log Data
    void resetLogFile();
    static void writeToNotes(const QString &data);
    void initializeLogFile();
    void closeLogFile();

private slots:
        void onPortSelected(const QString &portName);

        void portStatus(const QString&);

        void handleTimeout();

        void onDataReceived();

        quint8 calculateChecksum(const QByteArray &data);


        void showGuiData(const QByteArray &byteArrayData);

        void plotData(QCustomPlot *plot,QVector<double>xData,QVector<double>yData);

        void initializePlots();

        void on_pushButton_save_clicked();

        bool saveToExcel(const QVector<double> &sampleCount,
                         const QVector<double> &xVal,
                         const QVector<double> &yVal,
                         const QVector<double> &zVal,
                         const QString &filePath);

        void on_pushButton_clearPlots_clicked();
        void on_pushButton_clearPoints_clicked();

        void on_pushButton_gEnable_clicked();

        void on_pushButton_plotShock_clicked();

        void onBaudRateChanged(const QString &);

signals:

void sendMsgId(quint8 id);

private:
    Ui::MainWindow *ui;
    serialPortHandler *serialObj;

    //Log handling

    static QFile logFile;
    static QTextStream logStream;

    QTimer *responseTimer = nullptr;
    QVector<QByteArray> sendChunks;
    int currentChunkIndex = 0;

    QElapsedTimer elapsedTimer;
    qint64 totalTimeMs = 0;
    int shockCount=0;

    QTimer *dataTimer;
    QVector<QVector<double>> allX;
    QVector<QVector<double>> allY;
    QVector<QVector<double>> allZ;
    QVector<double>sampleIndex;
    quint8 gValue;

    QMap<QCustomPlot*, QVector<QCPItemTracer*>> tracerMap;
    QMap<QCustomPlot*, QVector<QCPItemText*>> labelMap;


};
#endif // MAINWINDOW_H
