#include "serialporthandler.h"

serialPortHandler::serialPortHandler(QObject *parent) : QObject(parent)
{
    serial = new QSerialPort;
    connect(serial, &QSerialPort::readyRead, this, &serialPortHandler::readData);

}

serialPortHandler::~serialPortHandler()
{
    delete serial;
}

QStringList serialPortHandler::availablePorts()
{
    QStringList ports;
    foreach(const QSerialPortInfo &info, QSerialPortInfo::availablePorts())
    {
        ports<<info.portName();
        executeWriteToNotes("ports avaible");
    }
    return ports;
}

void serialPortHandler::setPORTNAME(const QString &portName, qint32 baudRate)
{
    buffer.clear();

    if (serial->isOpen())
    {
        serial->close();
    }

    serial->setPortName(portName);
    serial->setBaudRate(baudRate);
    serial->setDataBits(QSerialPort::Data8);
    serial->setParity(QSerialPort::NoParity);
    serial->setStopBits(QSerialPort::OneStop);
    serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!serial->open(QIODevice::ReadWrite))
    {
        qDebug() << "Failed to open port" << serial->portName();
        emit portOpening("Failed to open port"+serial->portName());
    }
    else
    {
        qDebug() << "Serial port" << serial->portName()
                 << "opened successfully at baud rate" << baudRate;
        emit portOpening( QString("Serial port %1 opened successfully at baudRate %2")
                          .arg(serial->portName()).arg(baudRate));
    }
}

float serialPortHandler::convertBytesToFloat(const QByteArray &data)
{
    if(data.size() != 4)
    {
        qDebug()<<"Insuffient data to convert into float";
    }

    // Assuming little-endian format
    QByteArray floatBytes = data;
    std::reverse(floatBytes.begin(), floatBytes.end()); // Convert to big-endian if needed

    float value;
    memcpy(&value, floatBytes.constData(), sizeof(float));
    return value;
}

quint8 serialPortHandler::chkSum(const QByteArray &data)
{
    // Ensure the QByteArray has at least two bytes (data + checksum)
    if (data.size() < 2) {
        throw std::invalid_argument("Data size must be at least 2 for checksum calculation.");
    }

    // Initialize checksum to 0
    quint8 checksum = 0;

    // Perform XOR for all bytes except the last one
    for (int i = 0; i < data.size() - 1; ++i) {
        checksum ^= static_cast<quint8>(data[i]);
    }

    qDebug()<<hex<<checksum<<"DEBUG_CHKSUM";
    return checksum;
}

QString serialPortHandler::hexBytesSerial(QByteArray &cmd)
{
    //**************************Visuals*******************
    QString hexOutput = cmd.toHex().toUpper();
    QString formattedHexOutput;

    for (int i = 0; i < hexOutput.size(); i += 2) {
        if (i > 0) {
            formattedHexOutput += " ";
        }
        formattedHexOutput += hexOutput.mid(i, 2);
    }
    return formattedHexOutput;
    //**************************Visuals*******************
}

void serialPortHandler::readData()
{
    qDebug()<<"------------------------------------------------------------------------------------";
    emit portOpening("------------------------------------------------------------------------------------");
    QByteArray ResponseData;
    // Read data from the serial port
    if (serial->bytesAvailable() == 0)
    {
        qWarning() << "No bytes available from serial port";
        return;
    }

    // Create a QMutexLocker to manage the mutex
    QMutexLocker locker(&bufferMutex); // Lock the mutex


    if (serial->bytesAvailable() < std::numeric_limits<int>::max())
    {
        buffer.append(serial->readAll()); // Append only if it won't exceed max size
        if (!buffer.isEmpty())
        {
            emit dataReceived();
            executeWriteToNotes("data Received:"+buffer.toHex());
            executeWriteToNotes("**********************");
        }
    }
    else
    {
        qWarning() << "Attempt to append too much data to QByteArray!";
        return;
    }
    quint8 msgId = id;

    if(static_cast<quint8>(buffer[0]) == 0x04 && buffer.size() >= 4)
    {

       ResponseData=buffer;
       executeWriteToNotes("enable response received"+ResponseData.toHex());
       emit guiDisplay(ResponseData);
       buffer.clear();

    }
    if(msgId ==0x01)
    {

    while(buffer.size()>9)
    {
        // Check start byte
        int start = buffer.indexOf(char(0x19));

        if (start == -1)
        {
            buffer.clear();
            return;
        }

        // Remove junk before header
        if (start > 0)
            buffer.remove(0, start);

        quint8 count = static_cast<quint8>(buffer[1]);

        int expectedSize = 2 + (count * 6) + 5;

        // Wait until full packet is received
        if (buffer.size() < expectedSize)
            return;

        // Now we have full packet → validate end byte
        if (static_cast<quint8>(buffer[expectedSize - 1]) == 0x04)
        {
            QByteArray ResponseData = buffer.left(expectedSize);

            buffer.remove(0, expectedSize);  // remove processed packet            
            emit guiDisplay(ResponseData);
            executeWriteToNotes("Received Packet:"+ResponseData.toHex());

        }

        else
        {
            return;
        }
    }
    }


}

void serialPortHandler::recvMsgId(quint8 id)
{
    qDebug() << "Received id:" <<hex<< id;
    this->id = id;
    buffer.clear();
}
