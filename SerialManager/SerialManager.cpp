#include "SerialManager.h"

SerialManager::SerialManager(QObject *parent) : QObject(parent)
{
	m_serialPort = new QSerialPort(this);

	// 核心：连接信号与槽
	// 1. 当系统缓冲区有新数据时，触发异步接收
	connect(m_serialPort, &QSerialPort::readyRead, this, &SerialManager::onReadyRead);

	// 2. 错误处理信号
	connect(m_serialPort, &QSerialPort::errorOccurred, this, &SerialManager::onErrorOccurred);
}

SerialManager::~SerialManager()
{
	closePort();
}

void SerialManager::scanAvailablePorts()
{
	qDebug() << "Available Ports:";
	// 使用 QSerialPortInfo 获取当前所有串口
	for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
		qDebug() << "Name:" << info.portName()
			<< "Description:" << info.description()
			<< "Manufacturer:" << info.manufacturer();
	}
}

bool SerialManager::openPort(const QString &portName, QSerialPort::BaudRate baudRate)
{
	if (m_serialPort->isOpen()) {
		m_serialPort->close();
	}

	m_serialPort->setPortName(portName);
	m_serialPort->setBaudRate(baudRate);
	m_serialPort->setDataBits(QSerialPort::Data8);
	m_serialPort->setParity(QSerialPort::NoParity);
	m_serialPort->setStopBits(QSerialPort::OneStop);
	m_serialPort->setFlowControl(QSerialPort::NoFlowControl);

	if (m_serialPort->open(QIODevice::ReadWrite)) {
		qDebug() << "Successfully opened port:" << portName;
		return true;
	}
	else {
		qDebug() << "Failed to open port:" << portName << "Error:" << m_serialPort->errorString();
		return false;
	}
}

void SerialManager::closePort()
{
	if (m_serialPort->isOpen()) {
		m_serialPort->close();
		qDebug() << "Port closed.";
	}
}

// ------------------ 异步发送 ------------------
void SerialManager::sendData(const QByteArray &data)
{
	if (!m_serialPort->isOpen()) {
		qWarning() << "Port is not open, cannot send data.";
		return;
	}

	// write() 是异步的，它把数据放入Qt内部的发送缓冲区后立即返回,将数据副本放到Qt 的内存拓扑图上。
	qint64 bytesWritten = m_serialPort->write(data);

	if (bytesWritten == -1) {
		qCritical() << "Failed to write data to serial port buffer.";
	}
	else {
		qDebug() << "Data buffered for sending, size:" << bytesWritten;
		// 注意：在 GUI 线程中，不需要手动调用 flush()，系统事件循环会自动刷新缓冲区发送数据
	}
}

// ------------------ 异步接收与缓冲区处理 ------------------
void SerialManager::onReadyRead()
{
	// 1. 从串口硬件/系统缓冲区读取所有当前可用数据，追加到我们的应用层接收缓冲区
	m_readBuffer.append(m_serialPort->readAll());

	qDebug() << "Current buffer size:" << m_readBuffer.size();

	// 2. 数据解析（处理粘包和断包的分包逻辑）
	// 假设我们的协议以 "\n" (换行符) 作为一条数据的结束标志
	while (m_readBuffer.contains('\n')) {
		int newlineIndex = m_readBuffer.indexOf('\n');

		// 提取一条完整的指令/数据
		QByteArray package = m_readBuffer.left(newlineIndex + 1);
		if (package == "hello\n") {
			sendData("hi \n");
		
		}
		else {
			sendData("already recieved! \n");
		}

		// 从缓冲区中移除已经处理的数据
		m_readBuffer.remove(0, newlineIndex + 1);

		// 触发信号，通知外部（如UI）收到了一条完整数据
		emit dataReceived(package);
	}
}

void SerialManager::onErrorOccurred(QSerialPort::SerialPortError error)
{
	if (error == QSerialPort::NoError) return;
	qCritical() << "Serial port error occurred:" << error << m_serialPort->errorString();
}