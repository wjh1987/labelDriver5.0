#include "runningInfoViewUi.h"

#include <QDateTime>
#include <QFileInfo>
#include <QHeaderView>
#include <QTableWidgetItem>

#include <ossTime.h>

#include "labelUiDef.hpp"

RunningInfoMasterUi::RunningInfoMasterUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
	: LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_tableWidget = new QTableWidget(0, 3, this);
	m_tableWidget->setHorizontalHeaderLabels(QStringList() << QStringLiteral("时间")
		<< QStringLiteral("设备")
		<< QStringLiteral("运行信息"));
	m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
	m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
	m_tableWidget->verticalHeader()->setVisible(false);
	m_tableWidget->horizontalHeader()->setStretchLastSection(true);

	qRegisterMetaType<OssJson>("OssJson");
	bool bRet = connect(this, &RunningInfoMasterUi::RunningInfoSignal,
		this, &RunningInfoMasterUi::OnRunningInfo, Qt::QueuedConnection);
}

RunningInfoMasterUi::~RunningInfoMasterUi()
{
	if (m_tableWidget != nullptr)
	{
		delete m_tableWidget;
		m_tableWidget = nullptr;
	}
}

void RunningInfoMasterUi::resizeEvent(QResizeEvent* event)
{
	if (m_tableWidget != nullptr)
	{
		m_tableWidget->move(0, 0);
		m_tableWidget->resize(width(), height());
		m_tableWidget->setColumnWidth(0, 100);
		m_tableWidget->setColumnWidth(1, 100);
	}
	LabelUiBase::resizeEvent(event);
}

bool RunningInfoMasterUi::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	if (initJson["maxLine"].ValueType() == JSON_INT_VAL)
	{
		m_maxLine = initJson["maxLine"].asInt();
		if (m_maxLine < 10)
		{
			m_maxLine = 10;
		}
	}

	int upperLevel = initJson["upperLevel"].asInt();
	if (upperLevel < 1)
	{
		upperLevel = 1;
	}
	// 默认注册到上一级（upperLevel=1，接口缺省值）
	RegistListenData(LD_RUNNING_INFO, (DeviceReportFun)&RunningInfoMasterUi::OnRecvRunningInfo, upperLevel);

	return true;
}

bool RunningInfoMasterUi::DeviceDeinit()
{
	RevokeListenData(LD_RUNNING_INFO, (DeviceReportFun)&RunningInfoMasterUi::OnRecvRunningInfo);
	return LabelUiBase::DeviceDeinit();
}

bool RunningInfoMasterUi::DeviceStart()
{
	return LabelUiBase::DeviceStart();
}

bool RunningInfoMasterUi::DeviceStop()
{
	return LabelUiBase::DeviceStop();
}

ReportManageHandleType RunningInfoMasterUi::OnRecvRunningInfo(LdDataType tDataType, OssJson& requestData)
{
	emit RunningInfoSignal(requestData);
	return ReportManage_Continue;
}

void RunningInfoMasterUi::OnRunningInfo(OssJson runningInfo)
{
	OssJson& msg = runningInfo["msg"];
	char acPriority[30];
	QTableWidgetItem* deviceId = new QTableWidgetItem(runningInfo["deviceId"].asCString());
	QTableWidgetItem* dateTime = new QTableWidgetItem(msg["dateTime"].asCString());
	QTableWidgetItem* info = new QTableWidgetItem(msg["info"].asCString());

	int row = m_tableWidget->rowCount();
	m_tableWidget->insertRow(row);

	m_tableWidget->setItem(row, 0, dateTime);
	m_tableWidget->setItem(row, 1, deviceId);
	m_tableWidget->setItem(row, 2, info);

	//auto strLogInfo = logInfo->text().toStdString();
	//printf("strLogInfo:%s\n", strLogInfo.c_str());

	if (row > m_maxLine)
	{
		m_tableWidget->removeRow(row - m_maxLine);
	}

	m_tableWidget->scrollToBottom();
}

OSS_EXTERN_BEG
static OssVersion g_version = {
	"V5.0.0.0",
	"runningInfoView",
	"wjh",
	__DATE__ " " __TIME__,
	"create runningInfoView driver,wjh 2026.12.7\n"
	"\n"
};

LABEL_UI_ENTRY(RunningInfoMasterUi)
OSS_EXTERN_END
