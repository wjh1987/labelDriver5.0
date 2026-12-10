// labelUi.h : labelUi DLL 的主头文件
//

#pragma once


#include <json/ossJson.h>
#include "labelDriverDef.hpp"

#include <qwidget.h>



class DLL_API LabelUiBase;

OSS_EXTERN_BEG

/**
 *      创建DeviceUi实例的方法
 */
DLL_API LabelUiBase* CreateDriverUiInstance(QWidget* parentWidget, LabelDeviceBase* pParentDevice);
typedef LabelUiBase* (*CreateDriverUiInstanceFun)(QWidget* parentWidget, LabelDeviceBase* pParentDevice);


/**
 *      创建DeviceUi实例的方法
 */
DLL_API void FreeDriverUiInstance(LabelUiBase* pLabelUi);
typedef void (*FreeDriverUiInstanceFun)(LabelUiBase* pLabelUi);
OSS_EXTERN_END

/**
 *      定义驱动的入口，必须是LabelUiBase的派生类
 */
#define LABEL_UI_ENTRY(entry) OSS_EXTERN_BEG \
                                    DLL_API OssVersion* DriverGetVersion()\
										        {\
											        return &g_version;\
										        }\
                                    DLL_API LabelUiBase* CreateDriverUiInstance(QWidget* parentWidget, LabelDeviceBase *pParentDevice) \
                                                {\
                                                    entry *pE = (new entry(parentWidget,pParentDevice));\
                                                    return pE;\
                                                }\
                                    DLL_API void FreeDriverUiInstance(LabelUiBase* instance)\
									            {\
										            delete instance;\
									            }\
                        OSS_EXTERN_END





