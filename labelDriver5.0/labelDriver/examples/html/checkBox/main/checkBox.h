#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <qlineedit.h>
#include <QLabel>
#include <qcheckbox.h>
#include <QTimer>
#include <QPixmap>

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

	/**
	 *      绘制图标，图标铺满整个控件
	 */
	virtual void paintEvent(QPaintEvent* event) override;

	/**
	 *      鼠标进入/离开，控制提示的显示
	 */
	virtual void enterEvent(QEnterEvent* event) override;
	virtual void leaveEvent(QEvent* event) override;

public slots:
	/**
	 *		选中状态变化
	 */
	void OnStateChanged(int state);

	/**
	 *		鼠标停留达到提示延时，显示提示
	 */
	void OnTipTimeout();

public:


	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()


private:
	/**
	 *		按当前控件大小重新生成显示用的图标
	 */
	void updateScaledIcon();

	/**
	 *		取消提示
	 */
	void hideTips();

private:
	QCheckBox* m_checkBox = nullptr;
	LabelDeviceBase* m_toDevice = nullptr;
	QPixmap		m_icon;						//原始图标
	QPixmap		m_scaledIcon;				//按控件大小缩放后的图标
	QString		m_tips;						//提示内容
	QTimer*		m_tipTimer = nullptr;		//提示延时定时器
};


