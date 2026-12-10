#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <qmetaobject.h>
#include <qmetatype.h>

MainWindow::MainWindow(int argc, const char** argv, const char* configFile, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
	,m_configFile(configFile)
	, m_argc(argc)
	,m_argv(argv)
{
    ui->setupUi(this);

	qRegisterMetaType<MainWindow>("MainWindow");

	showMaximized();

	InitDrivers();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::InitDrivers()
{
	OssVersion* version = DriverGetVersion();
	if (version)
	{
		printf("     name:%s\n"
			"  version:%s\n"
			"   author:%s\n"
			"     date:%s\n"
			"     desc:%s\n"
			, version->name, version->version, version->author, version->date, version->desc);
	}

	m_mainView = CreateDriverUiInstance(this,nullptr);
	if (m_mainView == nullptr)
	{
		printf("create driver instance failed\n");
		return ;
	}

	OssJson initParam;
	/**
	*@initJson       初始化参数
		* 需要包含如下内容，不保护则会默认
		* initJson["id"] = "deviceMain"       //默认的设备ID
		* 以下参数在首次调用接口时需要
		* initJson["drvDir"] = "./drvs"       //驱动的存放路径
		* initJson["labelConfig"] = "./labelConfig.cfg" //实例化驱动的配置文件
		* initJson["needConsoleLog"] = true //是否需要注册控制台输出的日志
	 */
	initParam["labelConfig"] = m_configFile.c_str();
	if (!m_mainView->DeviceInit(initParam))
	{
		printf("device init failed\n");
		FreeDriverUiInstance(m_mainView);
		m_mainView = nullptr;
		return;
	}

	if (!m_mainView->DeviceStart())
	{
		printf("device start failed\n");
		m_mainView->DeviceDeinit();
		FreeDriverUiInstance(m_mainView);
		m_mainView = nullptr;
		return;
	}

	m_mainView->show();

	//获取默认处理main函数入参的设备
	m_mainView->SendCommand("handleMainArgs", (WParam)m_argc,(LParam) m_argv);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
	//程序退出时释放
	if (m_mainView)
	{
		m_mainView->DeviceStop();
		m_mainView->DeviceDeinit();
		FreeDriverUiInstance(m_mainView);
		m_mainView = nullptr;
	}
}

/**
	*      窗口改变尺寸
	*/
void MainWindow::resizeEvent(QResizeEvent* event)
{
	QObjectList childlist = this->children(); //获取子类列表

	if (m_mainView)
	{
		m_mainView->move(0, 0);
		m_mainView->resize(width(), height());
	}
}