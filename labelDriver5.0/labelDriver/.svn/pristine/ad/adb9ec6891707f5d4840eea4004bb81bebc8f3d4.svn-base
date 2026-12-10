#include "logUdp.h"
#include <ossThread.h>
#include <ossTime.h>
#include <json/ossJson.h>
#include <ossDir.h>
#include <OssList.h>
#include <ossString.h>


BEGIN_OSS_MESSAGE_MAP(LogUdp, LabelDeviceBase)
END_OSS_MESSAGE_MAP()

LogUdp::LogUdp(LabelDeviceBase* pParent)
	:LabelDeviceBase(pParent)
	, m_udpServer(OSS_INVALID_SOCKET)
{
	m_udpServer = OssCreateUdpSocket();
}

LogUdp::~LogUdp(void)
{
	if (m_udpServer != OSS_INVALID_SOCKET)
	{
		OssCloseSocket(m_udpServer);
	}
}

bool LogUdp::DeviceInit(OssJson& initJson)
{
	if (!LabelDeviceBase::DeviceInit(initJson))
	{
		return false;
	}

	//初始化日志文件
	InitLogMaster(initJson);

	//注册到顶级(upperLevel取较大值)，以便接收整棵设备树的日志
	RegistListenData(LD_LOG, (DeviceReportFun)&LogUdp::OnDeviceLogInfoReport, 9999);

	return true;
}

bool LogUdp::DeviceDeinit()
{
	RevokeListenData(LD_LOG, (DeviceReportFun)&LogUdp::OnDeviceLogInfoReport);

	return LabelDeviceBase::DeviceDeinit();
}

bool LogUdp::DeviceStart()
{
	return LabelDeviceBase::DeviceStart();
}

bool LogUdp::DeviceStop()
{
	return	LabelDeviceBase::DeviceStop();
}

ReportManageHandleType LogUdp::OnDeviceLogInfoReport(LdDataType tDataType, OssJson& jsonReportData)
{
	if (m_udpServer == OSS_INVALID_SOCKET || m_serverIp == 0)
	{
		return ReportManage_Continue;
	}
	OssJson& deviceId = jsonReportData["deviceId"];
	OssJson& msg = jsonReportData["msg"];
	OssJson& priority = msg["priority"];
	OssJson& dateTime = msg["dateTime"];
	OssJson& logInfo = msg["logInfo"];

	OssAutoCritical autoCritical(m_fileCritical);

	char acTitle[100];
	int iLen = OssSnprintf(acTitle, sizeof(acTitle), "%03d %s %s :", priority.asInt(), dateTime.asCString(), deviceId.asCString());
	
	OssSocketSendto(m_udpServer, acTitle, iLen, m_serverIp, m_serverPort);
	OssSocketSendto(m_udpServer, (char*)logInfo.asCString(), logInfo.Size() - 1, m_serverIp, m_serverPort);//写入文件

	return ReportManage_Continue;
}

/**
	*		初始化日志管理
	*/
void LogUdp::InitLogMaster(OssJson& initJson)
{
	OssJson& serverIp = initJson["serverIp"];
	if (serverIp.ValueType() == JSON_STRING_VAL)
	{
		m_serverIp = OssGetIp(serverIp.asCString());
	}
	else
	{
		m_serverIp = OssGetIp("127.0.0.1");
	}

	OssJson& serverPort = initJson["serverPort"];
	m_serverPort = serverPort.asInt();
	if (m_serverPort == 0)
	{
		m_serverPort = 1123;
	}

}




