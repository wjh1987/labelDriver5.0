#pragma once
#include "labelDeviceBase.hpp"
#include <ossDir.h>

class LogFile:public LabelDeviceBase
{
public:
	LogFile(LabelDeviceBase* pParent);
	virtual ~LogFile(void);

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

	/**
	 *		获取日志信息请求
	 */
	int OnGetLogMsg(const OssJson&request,OssJson& response);

private:
	ReportManageHandleType OnDeviceLogInfoReport(LdDataType tDataType,OssJson& jsonReportData);

	/**
	 *		初始化日志管理
	 */
	void InitLogMaster(OssJson& initJson);
private:
	Handle				m_hFileHandle;
	int					m_iFileIndex;
	int					m_iCurrSize;
	int					m_iFileMaxSize = 1024*1024;
	int					m_iFileNumMax = 10;
	char				m_acLogPath[OSS_MAX_PATH];
	OssCritical			m_fileCritical;
};

