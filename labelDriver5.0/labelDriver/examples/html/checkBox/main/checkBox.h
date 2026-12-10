#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <qlineedit.h>
#include <QLabel>
#include <qcheckbox.h>

//division
class CheckBox : public LabelUiBase
{
	Q_OBJECT

public:
	CheckBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~CheckBox();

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

protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

public slots:
	/**
	 *		选中状态变化
	 */
	void OnStateChanged(int state);

public:


	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()


private:
	QCheckBox* m_checkBox = nullptr;
	LabelDeviceBase* m_toDevice = nullptr;
};


