#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>


class ToolsGroup : public LabelUiBase
{
public:
	ToolsGroup(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~ToolsGroup();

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
	virtual void paintEvent(QPaintEvent* event) override;
	virtual void mouseMoveEvent(QMouseEvent* event) override;
	virtual void focusOutEvent(QFocusEvent* e) override;
	virtual void mousePressEvent(QMouseEvent* event) override;
	virtual void mouseReleaseEvent(QMouseEvent* event) override;
	//virtual void mousePressEvent(QMouseEvent* event) override;

	/**
	 *      子窗口初始化
	 */
	virtual void onInitSubWidget(LabelUiBase* pSubWidget) override;

	/**
	 *      子窗口逆初始化
	 */
	virtual void onDeinitSubWidget(LabelUiBase* pSubWidget) override;
public:
	/**
	 *		按固定窗口大小调整子窗口(无滚动条的情况)
	 */
	void adjustSubWidgetByFixed(int cx, int cy);

private:
	std::vector<LabelUiBase*>	m_childList;
};


