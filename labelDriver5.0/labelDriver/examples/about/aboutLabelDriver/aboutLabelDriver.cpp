// ./about/About.cpp : 实现文件
//
#include "aboutLabelDriver.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <QPainter>
#include <QTextOption>

AboutUi::AboutUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_driverInfos = new QTableWidget(0, 5, this);
	m_driverInfos->setHorizontalHeaderLabels(QStringList() << "name" << "version" << "author" << "date"<<"desc");


	qRegisterMetaType<OssJson>("OssJson");
	connect(this, SIGNAL(AddDriverInfoSignal(OssJson)), this, SLOT(OnAddDriverInfo(OssJson)), Qt::ConnectionType::QueuedConnection);
	
}

AboutUi::~AboutUi()
{
}

/**
	 *      初始化实例的方法
	 */
bool AboutUi::DeviceInit(OssJson& initJson)
{
	return LabelUiBase::DeviceInit(initJson);
}

/**
*      逆初始化方法
*/
bool AboutUi::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	*      启动start之后说明驱动设备都已经准备好了
   */
bool AboutUi::DeviceStart()
{
	LabelDeviceBase* deviceDriverManage = GetDeviceById("driverManage");
	if (deviceDriverManage)
	{
		OssJson request;
		OssJson response;

		if (deviceDriverManage->SendRequestCommand("getAllDriverInfo", request, response) == MSG_OK)
		{
			WriteLog("getAllDriverInfo OK\n");
			emit AddDriverInfoSignal(response);
		}
		else
		{
			WriteLog("getAllDriverInfo error\n");
		}
	}
	else
	{
		WriteLog("deviceDriverManage id is nullptr:%s\n", "driverManage");
	}

	LabelDeviceBase* driverUiManage = GetDeviceById("uiDriverManage");
	if (driverUiManage)
	{
		OssJson request;
		OssJson response;

		if (driverUiManage->SendRequestCommand("getAllDriverInfo", request, response) == MSG_OK)
		{
			emit AddDriverInfoSignal(response);
		}
		else
		{
			WriteLog("getAllDriverInfo error\n");
		}
	}
	else
	{
		WriteLog("driverUiManage id is nullptr:%s\n", "uiDriverManage");
	}
	
	return LabelDeviceBase::DeviceStart();
}

/**
 *      停止主线程
*/
bool AboutUi::DeviceStop()
{
	
	return LabelDeviceBase::DeviceStop();
}

void AboutUi::paintEvent(QPaintEvent* event)
{
	LabelUiBase::paintEvent(event);

	QPainter painter(this);

	const char* desc = "本程序基于标签驱动框架，当前仅在windows上有正式发布，如果您对本框架或者本程序感兴趣，"
		"或者有移植到其他平台的移植，请发信息到wjh_2010@163.com中，本程序的所有代码支持所有平台的移植。wjh 2026年12月6日";

	QRect rect(0,0,width(),height()/3);
	painter.setFont(QFont("宋体", 16));
	painter.drawText(rect, desc, Qt::AlignmentFlag::AlignHCenter | Qt::AlignmentFlag::AlignVCenter);
}

/**
	 *      窗口改变尺寸
	 */
void AboutUi::resizeEvent(QResizeEvent* event)
{
	m_driverInfos->move(0, height()/3);
	m_driverInfos->resize(width(), height()*2/3);

	m_driverInfos->setColumnWidth(0, 150);
	m_driverInfos->setColumnWidth(1, 100);
	m_driverInfos->setColumnWidth(2, 150);
	m_driverInfos->setColumnWidth(3, 150);
	m_driverInfos->setColumnWidth(4, width() - 550);
}

void AboutUi::OnAddDriverInfo(OssJson driverInfos)
{
	OssJson& versions = driverInfos["msg"]["driverInfos"];
	if (versions.ValueType() != JSON_ARRAY_VAL)
	{
		WriteLog("OnAddDriverInfo versions valueType error:%d\n", versions.ValueType());
		return;
	}

	for (int i = 0; i < versions.Size(); i++)
	{
		OssJson& jsonVersion = versions[i];
		//snprintf(acVersionInfo, sizeof(acVersionInfo), "name:%s\nversion:%s\nauthor:%s\ndate:%s\ndesc:%s"
		//	, version["name"].asCString(), version["version"].asCString(), version["author"].asCString()
		//	, version["date"].asCString(), version["desc"].asCString());

		QTableWidgetItem* name = new QTableWidgetItem(jsonVersion["name"].asCString());
		QTableWidgetItem* version = new QTableWidgetItem(jsonVersion["version"].asCString());
		QTableWidgetItem* author = new QTableWidgetItem(jsonVersion["author"].asCString());
		QTableWidgetItem* date = new QTableWidgetItem(jsonVersion["date"].asCString());
		QTableWidgetItem* desc = new QTableWidgetItem(jsonVersion["desc"].asCString());

		int row = m_driverInfos->rowCount();
		m_driverInfos->insertRow(row);

		m_driverInfos->setItem(row, 0, name);
		m_driverInfos->setItem(row, 1, version);
		m_driverInfos->setItem(row, 2, author);
		m_driverInfos->setItem(row, 3, date);
		m_driverInfos->setItem(row, 4, desc);
	}
}

static OssVersion g_version={
	"V5.0.0.0",
	"about",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create about label driver.wmissing 2023.08.19\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(AboutUi)

