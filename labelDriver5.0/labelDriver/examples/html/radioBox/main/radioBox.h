#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <qlineedit.h>
#include <QLabel>
#include <qradiobutton.h>

//division
class RadioBox : public LabelUiBase
{
public:
	RadioBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~RadioBox();

	/**
	 *      初始化实例的方法
	 */
	virtual bool DeviceInit(OssJson& initJson) override;

	/**
   *      逆初始化方法
   */
	virtual bool DeviceDeinit() override;

	/**
	*      判断当前窗口是否为isRadioBox类对象
	*/
	static bool isRadioBox(QWidget* pWidget);
protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

public:
	

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

	int OnGetValue(WParam wParam, LParam lParam);
private:
	QRadioButton* m_radioBtn = nullptr;
};


