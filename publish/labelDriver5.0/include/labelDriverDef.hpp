/**
 *      标签驱动相关定义
 */
#ifndef LABEL_DRIVER_DEF_H
#define LABEL_DRIVER_DEF_H
#include <ossThread.h>
#include <ossTime.h>
#include <json/ossJson.h>
#include <ossList.h>
#include <ossString.h>
#include <ossDll.h>

#define DEVICE_BASE_ID_LEN      30		//本级设备ID的长度
#define DEVICE_ID_MAX			256		//针对多级的设备ID长度

//定义session名称
#define SESSION_NAME			"wjhlumei"
#define SESSION_KEY				"session"
#define SET_SESSION_KEY			"setSession"

///数据类型定义
typedef enum
{
	LD_BOOT,			//启动与退出信息
	LD_LOG,				//日志信息
    LD_STATUS,			//状态消息
	LD_ALARM,			//告警信息
    LD_DATA,			//数据信息
    LD_REQUEST,			//请求消息
    LD_RESPONSE,		//请求反馈消息   
	LD_CANCEL_REQUEST,	//取消请求
	LD_RUNNING_INFO,	//程序运行数据
	LD_PROGRESS_INFO,	//进度条数据
    LD_TYPE_COUNT =255,
}LdDataType;

typedef enum{
	LD_NONE_STATUS,		//无状	
	LD_INITIALIZING,		//初始化中
	LD_INITIALIZED,		//初始化完毕
	LD_STARTING,			//启动中
	LD_STARTED,			//已启动
	LD_RUNNING,			//运行中
	LD_STOPING,			//停止中
	LD_STOPED,			//已停止
	LD_DEINITIALIZING,	//逆初始化中
	LD_DEINITIALIZED,		//逆初始化完毕
}LdStatus;

/**
 *		设备状态定义
 */
typedef enum
{
	LD_STATUS_NONE,		//未知状态
	LD_STATUS_ONLINE,		//在线状态
	LD_STATUS_OFFLINE,	//离线状态

	LD_STATUS_USER_DEF = 1024,	//超过此值的状态由用户具体定义	
}DeviceStatus;
 
///消息定义
#define SET_DEVICE_ID_MSG                           (MSG_USER+10)     //设置设备ID消息
#define HANDL_REQUEST_MSG                           (MSG_USER+11)     //处理请求消息,wParam参考“处理请求的消息体(WParam)”
#define GET_DEVICE_INSTANCE_MSG						(MSG_USER+12)	  //获取设备句柄
#define REGIST_MEMORY_POOL                          (MSG_USER+14)     //注册内存池
#define REVOKE_MEMORY_POOL                          (MSG_USER+15)     //撤销内存池
#define NOTIFY_REGIST_RESULT_MSG                    (MSG_USER+16)     //告知注册结果的消息
#define IS_REMOTE_DEVICE							(MSG_USER+17)     //判断是否为远程设备
#define IS_MASTER_DEVICE							(MSG_USER+18)     //判断是否为Master设备
#define GET_DEVICE_STATUS_MSG						(MSG_USER+19)     //获取设备状态消息,返回值参考DeviceStatus
#define SEND_LD_DATA_MSG							(MSG_USER + 30)	 //发送数据

#define INVERSE_INIT_DEVICE_REQUEST                 (MSG_USER+44)     //驱动逆初始化消息 请求

#define LD_MSG_MAX								(MSG_USER+10000)	//最大的消息定义，超过本数值可以由其他模块自由定义

#define LD_DEVICE_TSIC_MAX						(0X7FFFFFFF)
#define LD_DEVICE_TSID_START					(0x40000000)//使用这个数字来区分界面请求和设备请求

typedef enum {
	/** fatal */	LOG_PRIORITY_FATAL = 000,
	/** alert */	LOG_PRIORITY_ALERT = 100,
	/** crit */	    LOG_PRIORITY_CRIT = 200,
	/** error */	LOG_PRIORITY_ERROR = 300,
	/** warn */	    LOG_PRIORITY_WARN = 400,
	/** notice */	LOG_PRIORITY_NOTICE = 500,
	/** info */	    LOG_PRIORITY_INFO = 600,
	/** debug */	LOG_PRIORITY_DEBUG = 700,
	/** trace */	LOG_PRIORITY_TRACE = 800,
	/** notset */	LOG_PRIORITY_NOTSET = 900,
	/** unknown */	LOG_PRIORITY_UNKNOWN = 1000
}LogPriority;

class LabelDeviceBase ;


typedef enum
{
	ReportManage_Ok,
	ReportManage_Continue,		//消息继续处理
	ReportManage_Stop			//消息停止处理
}ReportManageHandleType;

/**
 *      信息上报
 *@dwDataType        消息类型
 *@requestData		请求数据
 *@response			反馈的数据
 *@return           成功返回当前处理的事件ID
 *					失败返回0
 *notes:
 *	const OssJson& requestData 改为 OssJson& requestData,主要是因为很多应用中需要将处理数据增加一些信息后在处理。
 */
typedef ReportManageHandleType (LabelDeviceBase::*DeviceReportFun)(LdDataType tDataType,OssJson& requestData);

/**
 *		运行数据
 */
typedef struct LdRunningInfo_tag
{
	const char* pcFlag;
	const char* pcFunctionName;
	const char* pcFileName;			//文件名称
	int	iLine;				//所在文件的行数
	const char* pcDeviceId;
	DWord		dwCallTime;			//调用时间	
	DWord		dwConsumingTime;	//消耗时间
	DWord		dwThreadId;			//线程ID
}LdRunningInfo;

#define BEG_CALL_FLAG		"beginCall"
#define END_CALL_FLAG		"endCall"

#define LD_BEG_CALL()	{\
	LdRunningInfo		dri={BEG_CALL_FLAG,(const char*)__FUNCTION__,(const char*)__FILE__,__LINE__,GetDeviceId(),OssGetTickCount(),OssGetCurrentThreadId()}; \
	DeviceReport(LD_RUNNING_INFO,(char*)&dri,sizeof(dri));\
}

#define LD_END_CALL()	{\
	LdRunningInfo		dri={END_CALL_FLAG,(const char*)__FUNCTION__,(const char*)__FILE__,__LINE__,GetDeviceId(),OssGetTickCount(),OssGetCurrentThreadId()}; \
	DeviceReport(LD_RUNNING_INFO,(char*)&dri,sizeof(dri));\
}

OSS_EXTERN_BEG
/**
 *      获取版本信息接口
 */
DLL_API OssVersion* DriverGetVersion();
typedef OssVersion* (*DriverGetVersionFun)();

/**
 *      创建Device实例的方法
 */
DLL_API LabelDeviceBase* CreateDriverInstance(LabelDeviceBase* pLabelDevice);
typedef LabelDeviceBase* (*CreateDriverInstanceFun)(LabelDeviceBase* pLabelDevice);


/**
 *      创建Device实例的方法
 */
DLL_API void FreeDriverInstance(LabelDeviceBase* instance);
typedef void (*FreeDriverInstanceFun)(LabelDeviceBase* pLabelDevice);
OSS_EXTERN_END

/**
 *      定义驱动的入口，必须是LabelDriverBase的派生类
 */
#define LABEL_DRIVER_ENTRY(entry) DLL_API OssVersion* DriverGetVersion()\
										{\
											return &g_version;\
										}\
									DLL_API LabelDeviceBase* CreateDriverInstance(LabelDeviceBase *pLabelDevice) \
                                                {\
													entry* pIns = (new entry(pLabelDevice));\
													if (pIns) pIns->SetVersionFun(DriverGetVersion);\
                                                    return pIns;\
                                                }\
									DLL_API void FreeDriverInstance(LabelDeviceBase* instance)\
									{\
										delete instance;\
									}
								  


#endif