//#include <QCoreApplication> // 如果不需要界面，用 QCoreApplication 即可
//#include <QTimer>
//#include <QString>
//#include "SerialManager.h"
//
//int main(int argc, char *argv[])
//{
//	QCoreApplication a(argc, argv);
//
//	// 1. 实例化你的串口管理类
//	SerialManager serialManager;
//
//	// 2. 扫描一下当前可用的串口，方便你在控制台查看应该填哪个 COM 口
//	serialManager.scanAvailablePorts();
//
//	// 3. 尝试打开串口（请将 "COM1" 替换为你电脑上实际存在的串口，比如 "COM3" 或 "COM4"）
//	// 这里的波特率选用常见的 115200
//	QString targetPort = "COM1";
//	if (serialManager.openPort(targetPort, QSerialPort::Baud115200)) {
//
//		// 4. 准备你要发送的 QByteArray 数据
//		// 你的代码中是以 '\n' 换行符作为协议结束符的，所以发送的数据最好带上 '\n'
//		QByteArray myData = "Hello Terminal, This is an async message!\n";
//
//		// 5. 调用你的异步发送函数
//		// 此时数据被丢进了 Qt 的内部发送缓冲区，main 线程不会被卡住
//		serialManager.sendData(myData);
//
//		qDebug() << QString::fromLocal8Bit("main 函数：数据已提交给 Qt 缓冲区，等待事件循环自动发送...");
//	}
//	else {
//		qCritical() << QString::fromLocal8Bit("无法继续，因为串口打开失败。");
//		return -1;
//	}
//
//	// 6. 特别注意：由于是异步的，如果我们直接 return 0，程序会瞬间关闭，数据就发不出去了。
//	// 我们用一个定时器，在 2 秒钟后触发退出，给事件循环留出足够的时间把缓冲区的数据发完。
//	QTimer::singleShot(2000, &a, &QCoreApplication::quit);
//
//	// 7. 开启 Qt 事件循环（大总管开始干活，真正去驱动物理串口发送数据）
//	return a.exec();
//}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include <QString>
#include <QCoreApplication>
#include <QTimer>
#include "SerialManager.h"

int main(int argc, char *argv[])
{
	QCoreApplication a(argc, argv);

	SerialManager serialManager;

	//!!!!!!注意【核心测试点 1】和【核心测试点 2】同时运行注意代码逻辑
	//// 【核心测试点 1】：利用 Lambda 表达式连接自定义的 dataReceived 信号
	//// 当串口收到外部发来的、符合格式（带\n）的数据时，会自动触发这个 Lambda 打印出来
	//serialManager.openPort("COM1", QSerialPort::Baud115200);
	//QObject::connect(&serialManager, &SerialManager::dataReceived, [](const QByteArray &package) {
	//	qDebug() << "========================================";
	//	qDebug() << QString::fromLocal8Bit("[App 成功接收并解析出完整包]:")<< package.trimmed();
	//	qDebug() << "========================================";
	//});


	// 【核心测试点 2】：创建一个定时器，每隔 1 秒钟（1000毫秒）自动异步发送一次数据
	// 打开串口（请根据虚拟串口或实际硬件修改串口名）
	if (serialManager.openPort("COM1", QSerialPort::Baud115200)) {

	
		QTimer *sendTimer = new QTimer(&a);

		// 每次定时器到期，就组织一段带计数器的 QByteArray 发送出去
		static int count = 0;
		QObject::connect(sendTimer, &QTimer::timeout, [&serialManager]() {
			count++;
			QByteArray heartbeat = QString("Heartbeat Packet ID: %1\n").arg(count).toUtf8();

			// 调用你的异步发送
			serialManager.sendData(heartbeat);
		});

		// 启动定时器
		sendTimer->start(1000);
		qDebug() << "串口已就绪。定时发送已启动（每秒1次）。你可以尝试给该端口发送数据测试接收。";
	}
	else {
		return -1;
	}

	// 进入事件循环，程序会一直运行，直到你手动在控制台按 Ctrl+C 或者关闭程序
	return a.exec();
}

