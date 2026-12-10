#pragma once
#include "labelDeviceBase.hpp"
#include <ossDir.h>
#include <ossSocket.h>

class LogUdp:public LabelDeviceBase
{
public:
	LogUdp(LabelDeviceBase* pParent);
	virtual ~LogUdp(void);

	//如下为必须要求实现的方法;
    /**
     *      初始化实例的方法
     */
    virtual bool DeviceInit(OssJson& initJson) override;

	  /**
     *      逆初始化方法
     */
    virtual bool DeviceDeinit() override;

	/**
     *      开始主线程
    */
	virtual bool DeviceStart() override;

	/**
     *      停止主线程
    */
	virtual bool DeviceStop() override;

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()


private:
	ReportManageHandleType OnDeviceLogInfoReport(LdDataType tDataType,OssJson& jsonReportData);

	/**
	 *		初始化日志管理
	 */
	void InitLogMaster(OssJson& initJson);
private:
	Socket				m_udpServer = OSS_INVALID_SOCKET;
	DWord				m_serverIp = 0;
	Word				m_serverPort= 0;
	OssCritical			m_fileCritical;
};

