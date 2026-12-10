// ./about/About.cpp : 实现文件
//
#include "logViewUi.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include "LabelDeviceBase.hpp"
#include "logViewUi.h"
#include <QHeaderView>

// About
#define LOG_MSG   (LD_MSG_MAX + 1)

LogMasterUi::LogMasterUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_logTableWidget = new QTableWidget(0, 4, this);
	m_logTableWidget->setHorizontalHeaderLabels(QStringList() << "deviceId" << "priority" << "dateTime"<<"logInfo");

	//m_logTableWidget->horizontalHeader()->setSectionResizeMode
	//使用下面两句可以实现 
	//m_logTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);    //x先自适应宽度
	//m_logTableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);     //然后设置要根据内容使用宽度的列

	qRegisterMetaType<OssJson>("OssJson");

	connect(this, SIGNAL(LogSignal(OssJson)), this, SLOT(OnLog(OssJson)), Qt::ConnectionType::QueuedConnection);

}

LogMasterUi::~LogMasterUi()
{
	if (m_logTableWidget)
	{
		delete m_logTableWidget;
		m_logTableWidget = nullptr;
	}
}

/**
	 *      窗口改变尺寸
	 */
void LogMasterUi::resizeEvent(QResizeEvent* event)
{
	m_logTableWidget->move(0, 0);
	m_logTableWidget->resize(width(), height());

	OssJson& deviceIdWidth = m_property["deviceIdWidth"];
	OssJson& priorityWidth = m_property["priorityWidth"];
	OssJson& dateTimeWidth = m_property["dateTimeWidth"];
	OssJson& logInfoWidth = m_property["logInfoWidth"];

	int weights[4] = { 100,50,150,500 };
	
	if (deviceIdWidth.ValueType() == JSON_INT_VAL || deviceIdWidth.ValueType() == JSON_STRING_VAL)
	{
		weights[0] = deviceIdWidth.asInt();
	}
	if (priorityWidth.ValueType() == JSON_INT_VAL || deviceIdWidth.ValueType() == JSON_STRING_VAL)
	{
		weights[1] = priorityWidth.asInt();
	}
	if (dateTimeWidth.ValueType() == JSON_INT_VAL || deviceIdWidth.ValueType() == JSON_STRING_VAL)
	{
		weights[2] = dateTimeWidth.asInt();
	}
	if (logInfoWidth.ValueType() == JSON_INT_VAL || deviceIdWidth.ValueType() == JSON_STRING_VAL)
	{
		weights[3] = logInfoWidth.asInt();
	}

	int total = 0;
	for (size_t i = 0; i < 4; i++)
	{
		total += weights[i];
	}

	int maxWidths[4] = { 100,50,150,5000000 };
	int remain = width();
	for (size_t i = 0; i < 3; i++)
	{
		int w = 1.0 * width() * weights[i] / total;
		if (w > maxWidths[i])
		{
			w = maxWidths[i];
		}
		m_logTableWidget->setColumnWidth(i, w);
		remain -= w;
	}
	m_logTableWidget->setColumnWidth(3, remain);
}

/**
 *      初始化实例的方法
 */
bool LogMasterUi::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	if (!RegistListenData(LD_LOG,(DeviceReportFun)&LogMasterUi::OnRecvLogInfo,9999))
	{
		WriteLog("regist listen data failed,deviceId:%s\n",GetDeviceId());
		return false;
	}

	m_maxLine = initJson["maxLine"].asInt();
	if (m_maxLine < 10)
	{
		m_maxLine = 10;
	}

	return true;
}

/**
*      逆初始化方法
*/
bool LogMasterUi::DeviceDeinit()
{
	RevokeListenData(LD_LOG, (DeviceReportFun)&LogMasterUi::OnRecvLogInfo);

	return LabelUiBase::DeviceDeinit();
}

/**
	 *      开始主线程
	*/
bool LogMasterUi::DeviceStart()
{
	return LabelUiBase::DeviceStart();
}

/**
 *      停止主线程
*/
bool LogMasterUi::DeviceStop()
{
	return LabelUiBase::DeviceStop();
}

/**
	 *		接收日志信息
	 */
ReportManageHandleType LogMasterUi::OnRecvLogInfo(LdDataType tDataType, OssJson& requestData)
{
	emit LogSignal(requestData);
	return ReportManageHandleType::ReportManage_Continue;
}

void LogMasterUi::OnLog(OssJson logData)
{
	OssJson& msg = logData["msg"];
	char acPriority[30];
	snprintf(acPriority, sizeof(acPriority), "%d", msg["priority"].asInt());
	QTableWidgetItem* deviceId = new QTableWidgetItem(logData["deviceId"].asCString());
	QTableWidgetItem* priority = new QTableWidgetItem(acPriority);
	QTableWidgetItem* dateTime = new QTableWidgetItem(msg["dateTime"].asCString());
	QTableWidgetItem* logInfo = new QTableWidgetItem(msg["logInfo"].asCString());

	int row = m_logTableWidget->rowCount();
	m_logTableWidget->insertRow(row);

	m_logTableWidget->setItem(row, 0, deviceId);
	m_logTableWidget->setItem(row, 1, priority);
	m_logTableWidget->setItem(row, 2, dateTime);
	m_logTableWidget->setItem(row, 3, logInfo);

	//auto strLogInfo = logInfo->text().toStdString();
	//printf("strLogInfo:%s\n", strLogInfo.c_str());

	if (row > m_maxLine)
	{
		m_logTableWidget->removeRow(row - m_maxLine);
	}

	m_logTableWidget->scrollToBottom();
}

static OssVersion g_version={
	"V5.0.0.0",
	"logView",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to 5.0,wjh 2026.12.4\n"
	"create logView driver,wmissing 2023.8.6\n"   //不能加逗号，多次信息一次增加
	"\n"
};

LABEL_UI_ENTRY(LogMasterUi)


