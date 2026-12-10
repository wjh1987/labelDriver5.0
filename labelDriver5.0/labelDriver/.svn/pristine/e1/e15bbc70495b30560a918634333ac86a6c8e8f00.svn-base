/**
 *      设备基类
 */
#pragma once
#include <ossObject.h>
#include <ossString.h>
#include <ossDll.h>
#include <ossStdlib.h>
#include <ossMsgBase.h>
#include <hash/ossStringHashKey.h>
#include <ossTaskScheduler.h>
#include "labelDriverDef.hpp"

#ifdef WINDOWS_OS
#if defined( LABEL_DEVICE_API_EXPORT) 
#define LABEL_DEVICE_API  __declspec(dllexport)  
#else
#define LABEL_DEVICE_API  __declspec(dllimport)  
#endif
#endif


typedef OssVersion* (*DriverGetVersionFun)();
class CDeviceManage;
class CReportManage;

const int LabelDeviceBaseInstanceType = std::hash<std::string>{}("LabelDeviceBase");

class LABEL_DEVICE_API LabelDeviceBase :public OssMsgBase
{
public:
    /**
     *      构造接口
     *@pParent  父设备，所有实例必须传入父设备以便明确接口
     */
    LabelDeviceBase(LabelDeviceBase* pParent);
    LabelDeviceBase(LabelDeviceBase* pParent, CDeviceManage* deviceManage   );
    virtual ~LabelDeviceBase(void);

    /**
    *      初始化实例的方法
    *@initJson       初始化参数
    *               需要包含如下内容，不保护则会默认
    *               initJson["id"] = "deviceMain"       //默认的设备ID
    * 以下参数今在首次调用接口时需要
    *               initJson["drvDir"] = "./drvs"       //驱动的存放路径
    *               initJson["labelConfig"] = "./labelConfig.cfg" //实例化驱动的配置文件
    *               initJson["needConsoleLog"] = true //是否需要注册控制台输出的日志
    * 对于界面调用则需要补充如下参数：
    *               initJson["uiDir"] = "./uis"       //UI驱动的存放路径
    */
    virtual bool DeviceInit(OssJson& initJson);

    /**
    *      启动实例
    */
    virtual bool DeviceStart();

    /**
     *      运行本实例
     */
    virtual bool Running();

    /**
    *      停止实例
    */
    virtual bool DeviceStop();

    /**
     *      逆初始化方法
     */
    virtual bool DeviceDeinit();
   

    /**
    *      注册监听数据类型
    *@tDataType       数据类型，参考labelDriverDef.h中数据类型定义
    *@fReportFun      处理消息的成员函数
    *@upperLevel      注册到的层级，为0为注册到本实体，绝对大数则注册到顶级。
    *                 不同层级监听的数据不一样，越往上则数据越全。
    *@undefined         本参数调用者无需了解       
    */
    virtual bool RegistListenData(LdDataType tDataType, DeviceReportFun fReportFun,int upperLevel=1,long undefined=0);

    /**
     *      撤销监听数据
     */
    virtual bool RevokeListenData(LdDataType tDataType, DeviceReportFun fReportFun);
    
    /**
     *      发送请求
     *@requestParam     请求参数
     *@return           成功返回当前请求的事件ID
     *                  失败返回 0
     */
    virtual int SendReqest(OssJson& requestParam);

    /**
     *      发送回应
     *@return           成功返回当前请求的事件ID
     *                  失败返回 0
     */
    virtual int SendResponse(OssJson& responseParam);

    /**
     *      取消设置参数的任务
     *@cancelParam          请求参数
     *                      cancelParam[tsId] = 指定删除的请求ID，本ID与SendReqest/SendResponse的返回值一致
     *                      cancelParam[to]   = 指定目标的请求，参考调用SendReqest/SendResponse时传入的参数
     *                      cancelParam[from]  = 指定来源的请求，参考调用SendReqest/SendResponse时传入的参数
     *@return               成功返回被取消的tsId，如果有多个则返回最后一个tsId
     *                      失败返回0
     */
    virtual int CancelRequest(OssJson& cancelParam);

    /**
     *      获取驱动版本信息
     */
    virtual const OssVersion *GetDriverVersion() const ;

    virtual bool IsSupportThisInstanceType(int instanceType) override;

    /**
     *      从请求数据中复制部分必要的信息到反馈数据中
     */
    bool copyResponseInfoFromRequest(OssJson& response, const OssJson& request);

    /**
     *      获取设备ID
     */
    const char *GetDeviceId() const;

    /**
     *          设置设备ID，设备ID只能被设置一次，而且必须在调用DeviceStart函数之前设置，否则无效
     *             但如果DeviceStart调用失败则可以继续设置
     *@pcDeviceId       设备ID
     */
    bool SetDeviceId(const char* pcDeviceId);

    /**
     *      设置session值
     *@expiredTime      到期时间(单位毫秒)
     */
    bool SetSessionValue(OssJson& response,const char* key,const char* val,int expiredTime);
    bool SetSessionValue(OssJson& response, const char* key, int val, int expiredTime);

    /**
     *      获取指定的sessionvalue
     */
    const OssJson& GetSessionVal(const OssJson& request, const char* key);

    /**
     *      获取当前状态
     */
    LdStatus GetStatus() const;

    /**
     *      日志输出
     */
    void WriteLog(LogPriority priority,const char* format,...);
    void WriteLog(const char* format,...);

    /**
     *      进度报告
     */
    void ProgressReport(double progress, const char* format, ...);

    /**
     *      设备信息上报
     *@return       成功返回当前消息的tsId
     *              失败返回0
     */
    int DeviceReport(LdDataType tDataType, OssJson& reportData);

	/**
	 *		获取指定设备的设备
	 */
	virtual LabelDeviceBase* GetDeviceById(const char* pcDeviceId);

    /**
     *      设置获取版本信息的回调接口
     */
    void SetVersionFun(DriverGetVersionFun pFun);

    /**
     *      设置设备管理器(本接口一般是框架启动时调用，其他模块不能调用)
     */
    void SetDeviceManage(CDeviceManage* deviceManage);
    CDeviceManage* GetDeviceManage() const;

    /**
     *      拷贝设备管理器
     */
    void CopyDeviceManage(const LabelDeviceBase* device);

    /**
     *      获取当前的上报处理实例
     */
    CReportManage* GetReportManage() const;
    LabelDeviceBase* GetParentDevice() const;

    /**
     *      根据链路获取一个可接受消息的设备
     */
    LabelDeviceBase* GetRecipientDevice(OssMsgBase* recever) const;

    //声明消息映射表
    DECLARE_OSS_MESSAGE_MAP()

protected:


	/**
	 *		获取设备的版本信息
	 */
	int OnGetDeviceVersion(WParam wParam, LParam lParam);

    void WriteLogEx(LogPriority priority, const char* format, va_list a_args);
protected:
    LdStatus				m_status;
private:
    char					m_acDeviceId[DEVICE_BASE_ID_LEN];
    CDeviceManage* m_deviceManage = nullptr;
    CReportManage* m_reportManage = nullptr;

    DriverGetVersionFun         m_getVersionFun = nullptr;//获取版本信息的专用通道

    friend class DeviceMain;
    friend class LabelUiBase;
    friend class CUiDriverManage;
};

