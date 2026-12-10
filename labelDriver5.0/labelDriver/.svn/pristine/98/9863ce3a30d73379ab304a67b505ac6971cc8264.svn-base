// labelUi.h : labelUi DLL 的主头文件
//

#pragma once

#include "labelDriverDef.hpp"
#include "labelDeviceBase.hpp"
#include "labelUiDef.hpp"
#include <ossLock.h>
#include <Osslist.h>
#include <qwidget.h>

#ifdef WINDOWS_OS
#if defined( LABEL_BASE_UI_API_EXPORT) 
#define LABEL_BASE_UI_API  __declspec(dllexport)  
#else
#define LABEL_BASE_UI_API  __declspec(dllimport)  
#endif
#endif

const int LabelUiBaseInstanceType = std::hash<std::string>{}("LabelUiBase");

class LABEL_BASE_UI_API LabelUiBase : public QWidget,public LabelDeviceBase
{

public:
    LabelUiBase(QWidget* parentWidget, LabelDeviceBase* pParentDevice);
    virtual ~LabelUiBase();

    /**
   *      初始化实例的方法
   *@initJson       初始化参数
   *               需要包含如下内容，不保护则会默认
   *               initJson["id"] = "指定的ID"       //默认的设备ID
   */
    virtual bool DeviceInit(OssJson& initJson) override;

    /**
     *      逆初始化方法
     */
    virtual bool DeviceDeinit() override;

    /**
     *      注册监听数据类型
     *@tDataType       数据类型，参考labelDriverDef.h中数据类型定义
     *@fReportFun      处理消息的成员函数
     *@upperLevel      注册到的层级，为0为注册到本实体，绝对大数则注册到顶级。
     *                 不同层级监听的数据不一样，越往上则数据越全。
     *@undefined         本参数调用者无需了解  
     */
    virtual bool RegistListenData(LdDataType tDataType, DeviceReportFun fReportFun, int upperLevel = 1, long undefined = 0);

    /**
     *      撤销监听数据
     */
    virtual bool RevokeListenData(LdDataType tDataType, DeviceReportFun fReportFun);

    /**
     *      free all attached Ui
     */
    bool FreeAllAttachUi();

    /**
     *      获取当前窗口的属性
     *@return       以json的格式返回，默认返回空置
     */
    virtual const OssJson& GetProperty() const;

    virtual bool IsSupportThisInstanceType(int instanceType) override;

    /**
     *      判断当前窗口是否为LabelUiBase类对象
     */
    static bool isLabelUi(QWidget* pWidget);
protected:
    /**
     *      窗口改变尺寸
     */
    virtual void resizeEvent(QResizeEvent* event) override;

    /**
     *      关闭窗口时释放子窗口
     */
    virtual void closeEvent(QCloseEvent* event) override;

    ///新增虚函数
    /**
     *      子窗口初始化
     */
    virtual void onInitSubWidget(LabelUiBase* pSubWidget);

    /**
     *      子窗口逆初始化
     */
    virtual void onDeinitSubWidget(LabelUiBase* pSubWidget);

    //声明消息映射表
    DECLARE_OSS_MESSAGE_MAP()
protected:
    OssJson m_property; //当前窗口的属性
};






