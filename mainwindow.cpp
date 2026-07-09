#include "mainwindow.h"
#include "ui_mainwindow.h"

QFile MainWindow::logFile;
QTextStream MainWindow::logStream;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    serialObj = new serialPortHandler(this);
    dataTimer = new QTimer(this);

    responseTimer = new QTimer(this);
    responseTimer->setSingleShot(true);

    ui->comboBox_ports->addItems(serialObj->availablePorts());

    ui->spinBox_gVal->setRange(INT_MIN, INT_MAX);
    ui->spinBox->setRange(INT_MIN, INT_MAX);

    initializePlots();

    //connect(ui->pushButton_portsRefresh,&QPushButton::clicked,this,&MainWindow::refreshPorts);
    //connect(dataTimer,&QTimer::timeout,this,&MainWindow::onTimeOut);

    connect(ui->pushButton_refresh,&QPushButton::clicked,this,&MainWindow::refreshPorts);

    connect(ui->comboBox_ports,SIGNAL(activated(const QString &)),this,SLOT(onPortSelected(const QString &)));

    connect(ui->comboBox_baudRate,SIGNAL(activated(const QString &)),this,SLOT(onBaudRateChanged(const QString &)));

    connect(serialObj,&serialPortHandler::portOpening,this,&MainWindow::portStatus);

    connect(serialObj,&serialPortHandler::guiDisplay,this,&MainWindow::showGuiData);

    connect(responseTimer, &QTimer::timeout, this, &MainWindow::handleTimeout);

    connect(this,&MainWindow::sendMsgId,serialObj,&serialPortHandler::recvMsgId);

    connect(serialObj,&serialPortHandler::executeWriteToNotes,this,&MainWindow::writeToNotes);

    connect(serialObj, &serialPortHandler::dataReceived, this, &MainWindow::onDataReceived);

    resetLogFile();
    writeToNotes(+"    ******    "+QCoreApplication::applicationName() +
                 "     Application Started");
}


MainWindow::~MainWindow()
{
    writeToNotes(+"    ******    "+QCoreApplication::applicationName() +
                 "     Application Closed");
    delete ui;
    delete serialObj;
    delete responseTimer;
    closeLogFile();
}

void MainWindow::initializeLogFile() {
    if (!logFile.isOpen()) {
        logFile.setFileName("debug_notes.txt");
        if (!logFile.open(QIODevice::Append | QIODevice::Text)) {
            qCritical() << "Failed to open log file.";
        } else {
            logStream.setDevice(&logFile);
        }
    }
}

void MainWindow::resetLogFile() {
    // Close the log file if it is open
    if (logFile.isOpen()) {
        logStream.flush();
        logFile.close();
    }

    // Check if the file exists and delete it
    QFile::remove("debug_notes.txt");

    // Reinitialize the log file
    initializeLogFile();
}
void MainWindow::writeToNotes(const QString &data) {
    if (!logFile.isOpen()) {
        qCritical() << "Log file is not open.";
        return;
    }

    // Add a timestamp for each entry
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    logStream << "[" << timestamp << "] " << data << Qt::endl;
    logStream.flush(); // Ensure immediate write to disk
}

void MainWindow::closeLogFile() {
    if (logFile.isOpen()) {
        logStream.flush();
        logFile.close();
    }
}

quint8 MainWindow::calculateChecksum(const QByteArray &data)
{
    quint8 checkSum = 0;
    for(quint8 byte : data)
    {
        checkSum ^= byte;
    }

    return checkSum;
}

void MainWindow::refreshPorts()
{
    QString currentPort = ui->comboBox_ports->currentText();

    qDebug()<<"Refreshing ports...";
    ui->comboBox_ports->clear();
    QStringList availablePorts;
    ui->comboBox_ports->addItems(serialObj->availablePorts());
    ui->comboBox_ports->setCurrentText(currentPort);
}

void MainWindow::onPortSelected(const QString &portName)
{
   // QString portName = ui->comboBox_ports->currentText();
    qint32 baudRate = ui->comboBox_baudRate->currentText().toInt();
    serialObj->setPORTNAME(portName,baudRate);
}
void MainWindow::onBaudRateChanged(const QString &)
{
    QString portName = ui->comboBox_ports->currentText();
    qint32 baudRate = ui->comboBox_baudRate->currentText().toInt();

    serialObj->setPORTNAME(portName, baudRate);
}
void MainWindow::handleTimeout()
{
    QMessageBox::warning(this, "Timeout", "Hardware Not Responding!");
}

void MainWindow::onDataReceived()
{
    // Stop the timer since data has been received
    qDebug()<<"Hello stop it";
    if (responseTimer->isActive()) {
        responseTimer->stop();
    }
}
void MainWindow::portStatus(const QString &data)
{
    if(data.startsWith("Serial object is not initialized/port not selected"))
    {

        QMessageBox::critical(this,"Port Error","Please Select Port Using Above Dropdown");
    }

    if(data.startsWith("Serial port "))
    {
        QMessageBox::information(this,"Success",data);
    }

    if(data.startsWith("Failed to open port"))
    {

        QMessageBox::critical(this,"Error",data);
    }
}

void MainWindow::initializePlots()
{
    QColor adxlColors[] = {
        QColor(255, 60, 60),    // X - Bright Red
        QColor(255, 180, 0),    // Y - Deep Amber
        QColor(120, 180, 255),  // Z - Soft Sky Blue
        QColor(0, 200, 140)  ,   // New - Pleasant Teal Green
        QColor(180, 140, 255)   //purple
    };

    ui->customPlotX->addGraph(); ui->customPlotX->graph(0)->setPen(QPen(adxlColors[0], 1));
    ui->customPlotY->addGraph(); ui->customPlotY->graph(0)->setPen(QPen(adxlColors[2], 1));
    ui->customPlotZ->addGraph(); ui->customPlotZ->graph(0)->setPen(QPen(adxlColors[1], 1));


    ui->customPlotX->xAxis->setLabel("sampleCount");
    ui->customPlotY->xAxis->setLabel("sampleCount");
    ui->customPlotZ->xAxis->setLabel("sampleCount");


    ui->customPlotX->yAxis->setLabel("X");
    ui->customPlotY->yAxis->setLabel("Y");
    ui->customPlotZ->yAxis->setLabel("Z");


    QVector<QCustomPlot*> plots = {
        ui->customPlotX,
        ui->customPlotY,
        ui->customPlotZ,

    };


    for (QCustomPlot *plot : plots)
    {
        plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

        connect(plot, &QCustomPlot::plottableClick,
                this,
                [this, plot](QCPAbstractPlottable *plottable, int index, QMouseEvent *)
        {
            if (!plottable) return;

            QCPGraph *g = qobject_cast<QCPGraph*>(plottable);
            if (!g) return;

            auto point = g->data()->at(index);

            double x = point->key;
            double y = point->value;

            QCPItemTracer *tr = new QCPItemTracer(plot);
            tr->setGraph(g);
            tr->setGraphKey(x);
            tr->setStyle(QCPItemTracer::tsCircle);
            tr->setPen(QPen(Qt::red));
            tr->setBrush(Qt::red);
            tr->setSize(7);

            QCPItemText *lb = new QCPItemText(plot);
            lb->setPositionAlignment(Qt::AlignLeft | Qt::AlignTop);
            lb->position->setParentAnchor(tr->position);
            lb->position->setCoords(10, -10);

            lb->setText(QString("t = %1 s\nval = %2")
                        .arg(x, 0, 'f', 4)
                        .arg(y, 0, 'f', 4));

            lb->setColor(QColor(0, 255, 150));
            lb->setFont(QFont("Arial", 10));

            tracerMap[plot].append(tr);
            labelMap[plot].append(lb);

            plot->replot();
        });
    }


}
void MainWindow::showGuiData(const QByteArray &byteArrayData)
{
    QByteArray data = byteArrayData;
    if (static_cast<quint8>(data[0]) == 0x19 &&
        static_cast<quint8>(data[data.size() - 1]) == 0x04)
    {
        if (data.size() < 3)
            return;

        ui->lineEdit_shocks->setText(QString::number(shockCount));

        quint8 sampleCount = static_cast<quint8>(data[1]);

        int expectedSize = 2 + (sampleCount * 6) + 5;

        if (data.size() != expectedSize)
        {
            qDebug() << "Size mismatch";
            return;
        }

        QVector<double> xTemp, yTemp, zTemp,timeStamp;


        int index = 2;

        for (int i = 0; i < sampleCount; ++i)
        {
            qint16 x = (static_cast<quint8>(data[index + 1]) << 8) |
                        static_cast<quint8>(data[index]);

            qint16 y = (static_cast<quint8>(data[index + 3]) << 8) |
                        static_cast<quint8>(data[index + 2]);

            qint16 z = (static_cast<quint8>(data[index + 5]) << 8) |
                        static_cast<quint8>(data[index + 4]);

            double x_Data = x * 0.049;
            double y_Data = y * 0.049;
            double z_Data = z * 0.049;

            xTemp.append(x_Data);
            yTemp.append(y_Data);
            zTemp.append(z_Data);
            sampleIndex.append(i);

            index += 6;
        }
        quint32 value =
                (static_cast<quint32>(static_cast<quint8>(data[data.size() - 5]))      ) |
                (static_cast<quint32>(static_cast<quint8>(data[data.size() - 4])) << 8 ) |
                (static_cast<quint32>(static_cast<quint8>(data[data.size() - 3])) << 16) |
                (static_cast<quint32>(static_cast<quint8>(data[data.size() - 2])) << 24);

        float timeSec=value * 0.001f;

        ui->doubleSpinBox_timeOfFire->setValue(timeSec);

        plotData(ui->customPlotX,xTemp,sampleIndex);
        plotData(ui->customPlotY,yTemp,sampleIndex);
        plotData(ui->customPlotZ,zTemp,sampleIndex);


        // Store this shock separately
        allX.append(xTemp);
        allY.append(yTemp);
        allZ.append(zTemp);

        shockCount++;
        ui->lineEdit_shocks->setText(QString::number(shockCount));
    }
    else if (static_cast<quint8>(data[0]) == 0x04 && static_cast<quint8>(data[1]) == 0x19 && data.size() >= 4)
      {
         quint8 refValue = static_cast<qint8>(data[2]);

         double val = static_cast<double>(refValue);
        // this->val = val;
         if (refValue == gValue)
         {
             ui->pushButton_gEnable->setStyleSheet("background-color: green;");
         }
         else
         {
             ui->pushButton_gEnable->setStyleSheet("background-color: red;");
         }

       //  ui->pushButton_start->setEnabled(true);
         qDebug()<<"response received";
      }


    }

void MainWindow::plotData(QCustomPlot *plot,QVector<double>yData,QVector<double>xData)
{
    const int MAX_POINTS = 32;
    auto data_g=plot->graph(0)->data();
    if (data_g->size() > MAX_POINTS)
        data_g->removeBefore(32);

    plot->graph(0)->addData(xData,yData);
    plot->rescaleAxes(true);
    plot->replot();

}
bool MainWindow::saveToExcel(const QVector<double> &sampleCount,
                             const QVector<double> &xVal,
                             const QVector<double> &yVal,
                             const QVector<double> &zVal,
                             const QString &filePath)
{

    if (filePath.isEmpty()||xVal.isEmpty())
        return 0;

    QXlsx::Document xlsx;

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);

    const int MAX_ROWS_PER_SHEET = 1048576;

    int totalSize = xVal.size();
    int sheetIndex = 1;
    int shockCount=1;

    for (int start = 0; start < totalSize; start += MAX_ROWS_PER_SHEET)
    {
        QString sheetName = "Sheet_" + QString::number(sheetIndex++);
        xlsx.addSheet(sheetName);
        xlsx.selectSheet(sheetName);

        // Header
        xlsx.write(1, 1, "Samples",headerFormat);
        xlsx.write(1, 2, "X",headerFormat);
        xlsx.write(1, 3, "Y",headerFormat);
        xlsx.write(1, 4, "Z",headerFormat);

        int row = 2;

        for (int i = start; i < std::min(start + MAX_ROWS_PER_SHEET, totalSize); ++i)
        {
            if(sampleCount[i]==0)
            {
                xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 2), headerFormat);
                QString text = "ShockCount: " + QString::number(shockCount);
                xlsx.write(row, 1, text, headerFormat);
                shockCount++;
                row++;
            }

            xlsx.write(row, 1, sampleCount[i]);
            xlsx.write(row, 2, xVal[i]);
            xlsx.write(row, 3, yVal[i]);
            xlsx.write(row, 4, zVal[i]);

            row++;
        }
    }

    return xlsx.saveAs(filePath);
}
void MainWindow::on_pushButton_save_clicked()
{
    QString defaultName = "sensor_data_" +
            QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".xlsx";

    QString filePath = QFileDialog::getSaveFileName(
                this,
                "Save Excel File",
                QStandardPaths::writableLocation(QStandardPaths::DesktopLocation) + "/" + defaultName,
                "Excel Files (*.xlsx)"
                );


    QVector<double>sampleCount=sampleIndex;
    QVector<double>xVal;
    QVector<double>yVal;
    QVector<double>zVal;
    for (int i = 0; i < allX.size(); ++i)
    {
        xVal += allX[i];
        yVal += allY[i];
        zVal += allZ[i];
    }


    auto errorMsg = std::make_shared<QString>();

    QFuture<bool> future = QtConcurrent::run([=]() -> bool {
        try {
            if (!saveToExcel(sampleCount,xVal,yVal,zVal,filePath)) {   // your existing function
                throw std::runtime_error("Excel save failed");
            }
            return true;
        } catch (const std::exception &ex) {
            *errorMsg = ex.what();
            return false;
        }
    });

    auto *watcher = new QFutureWatcher<bool>(this);

    connect(watcher, &QFutureWatcher<bool>::finished, this, [=]() {
        if (!watcher->result()) {
            QMessageBox::critical(this, "Error", *errorMsg);
        } else {
            QMessageBox::information(this, "Success", "Saved successfully!");
        }

        watcher->deleteLater();
    });

    watcher->setFuture(future);
}


void MainWindow::on_pushButton_clearPlots_clicked()
{
        QList<QCustomPlot*> allPlots = {
        ui->customPlotX,
        ui->customPlotY,
        ui->customPlotZ,
    };

    for (QCustomPlot *plot : allPlots)
    {
        if (plot) {
            for (int i = 0; i < plot->graphCount(); ++i)
                plot->graph(i)->data()->clear();
            plot->replot();

         }
    }
    ui->spinBox_gVal->clear();
    ui->spinBox->clear();
    ui->lineEdit_shocks->setText("");
     ui->pushButton_gEnable->setStyleSheet("background-colour:transparent;");
    shockCount=0;

    on_pushButton_clearPoints_clicked();
}
void MainWindow::on_pushButton_clearPoints_clicked()
{

    auto clearPlot = [](QCustomPlot *plot)
    {
        if (!plot) return;

        // Loop backwards because removeItem changes index order
        for (int i = plot->itemCount() - 1; i >= 0; --i)
        {
            QCPAbstractItem *item = plot->item(i);

            if (qobject_cast<QCPItemTracer*>(item) ||
                    qobject_cast<QCPItemText*>(item))
            {
                plot->removeItem(item);
            }
        }

        plot->replot();
    };

    clearPlot(ui->customPlotX);
    clearPlot(ui->customPlotY);
    clearPlot(ui->customPlotZ);

    tracerMap.clear();
    labelMap.clear();
}


void MainWindow::on_pushButton_gEnable_clicked()
{
    responseTimer->start(2000);
    QByteArray getData;
    getData.append(0x91);
    getData.append(0x31);
    getData.append(0x60);
    getData.append(0x22);//chk

    emit sendMsgId(0x01);
    serialObj->writeData(getData);
    writeToNotes("gEnable command"+getData.toHex());



   allX.clear();
   allY.clear();
   allZ.clear();

}

void MainWindow::on_pushButton_plotShock_clicked()
{
    int shockIndex = ui->spinBox->value() - 1;
    if (shockIndex < 0 || shockIndex >= allX.size())
    {
        QMessageBox::warning(this,"Invalid","Invalid shock index");
        return;
    }
    QVector<double> xVal = allX[shockIndex];
    QVector<double> yVal = allY[shockIndex];
    QVector<double> zVal = allZ[shockIndex];
   // QVector<double> sampleCount = allIndex[shockIndex];

    plotData(ui->customPlotX,xVal,sampleIndex);
    plotData(ui->customPlotY,yVal,sampleIndex);
    plotData(ui->customPlotZ,zVal,sampleIndex);
}

