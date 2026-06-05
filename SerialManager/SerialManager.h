#pragma once
#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QByteArray>
#include <QDebug>

class SerialManager : public QObject
{
	Q_OBJECT
public:
	explicit SerialManager(QObject *parent = nullptr);
	~SerialManager();

	// 查找可用串口
	void scanAvailablePorts();

	// 打开和关闭串口
	bool openPort(const QString &portName, QSerialPort::BaudRate baudRate);
	void closePort();

	// 异步发送数据
	void sendData(const QByteArray &data);

signals:
	// 当收到完整/新数据时抛出该信号，供UI或其他模块使用
	void dataReceived(const QByteArray &data);

private slots:
	// 绑定 readyRead() 的槽函数
	void onReadyRead();

	// 处理错误
	void onErrorOccurred(QSerialPort::SerialPortError error);

private:
	QSerialPort *m_serialPort;
	QByteArray m_readBuffer; // 自定义缓冲区，用于处理粘包/断包
};