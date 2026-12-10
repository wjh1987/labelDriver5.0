#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <qlineedit.h>
#include <QLabel>
#include <QButtonGroup>

//division
class RadioGroup : public LabelUiBase
{
public:
	RadioGroup(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~RadioGroup();

	/**
	 *      初始化实例的方法
	 */
	virtual bool DeviceInit(OssJson& initJson) override;

	/**
   *      逆初始化方法
   */
	virtual bool DeviceDeinit() override;

	virtual bool DeviceStart() override;

	virtual bool DeviceStop() override;
protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

	/**
	 *      子窗口初始化
	 */
	virtual void onInitSubWidget(LabelUiBase* pSubWidget) override;

	/**
	 *      子窗口逆初始化
	 */
	virtual void onDeinitSubWidget(LabelUiBase* pSubWidget) override;

	/**
	 *		将所有子窗口的radioBox添加到
	 */
	void addChildRadioBox(QWidget* parent);
public:
	

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

	/**
	 *		获取值
	 */
	int OnGetValue(WParam wParam,LParam lParam);
private:
	QButtonGroup* m_group = nullptr;
	std::vector<LabelUiBase*>	m_childList;
	std::vector<LabelUiBase*>	m_radios;
};


