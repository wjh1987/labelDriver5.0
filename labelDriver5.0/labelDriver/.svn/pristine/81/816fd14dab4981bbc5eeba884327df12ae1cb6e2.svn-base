#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <qlineedit.h>
#include <QLabel>


//division
class Label : public LabelUiBase
{
public:
	Label(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~Label();

	/**
	 *      初始化实例的方法
	 */
	virtual bool DeviceInit(OssJson& initJson) override;

	/**
   *      逆初始化方法
   */
	virtual bool DeviceDeinit() override;

protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

public:
	

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

	/**
	 *		设置label显示的文字
	 *@wParam		文字字符串地址(const char*)
	 */
	int OnSetText(WParam wParam, LParam lParam);


private:
	QLabel* m_label = nullptr;
};


