/**
 *      设备基类
 */
#pragma once

#include "labelDriverDef.hpp"
#include "labelDeviceBase.hpp"


class LABEL_DEVICE_API AutoRunningInfo
{
public:
	AutoRunningInfo(LabelDeviceBase* pDevice,const char* pcFunctionName
						,	const char* pcFileName,const int	iLine
						, DWord dwThresholdMs);
	virtual ~AutoRunningInfo();

private:
	LabelDeviceBase*		m_pDevice;
	LdRunningInfo		m_dri;
	DWord					m_dwThresholdMs;	//阈值，超过指定时间才上报，单位毫秒
};

//
/**
 *		自动上报运行状态	
 *		使用本宏时需要特别注意，不能在会释放pDevice的函数中使用，否则会造成pDevice指向的地址为异常地址。
 */
#define AUTO_RUNNING_INFO(pDevice,dwThresholdMs) AutoRunningInfo autoRunningInfo(pDevice,(const char*)__FUNCTION__,(const char*)__FILE__,__LINE__,dwThresholdMs);

