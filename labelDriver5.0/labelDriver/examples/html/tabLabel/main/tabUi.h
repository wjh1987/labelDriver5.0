#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >

class tabUi : public LabelUiBase
{
public:
	tabUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~tabUi();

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

	/**
	 *      子窗口初始化
	 */
	virtual void onInitSubWidget(LabelUiBase* pSubWidget) override;

	/**
	 *      子窗口逆初始化
	 */
	virtual void onDeinitSubWidget(LabelUiBase* pSubWidget) override;
public:

private:
	QTabWidget            *m_tabControl;//窗口的创建需要使用new出来，直接创建在释放时会报异常。
};


