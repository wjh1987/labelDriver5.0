#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>

enum ScrollState
{
	SCROLL_NONE,	//常规状态
	SCROLL_ON,		//鼠标在上面
	SCROLL_CLICKED,	//鼠标按住
};

//division
class Division : public LabelUiBase
{
public:
	Division(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~Division();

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
	void adjustSubWidgetByFixed(int cx,int cy);

	/**
	 *		按不固定窗口调整大小(有滚动条的情况)
	 */
	void adjustSubWidgetByScroll(int cx,int cy);

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

	/**
	*		设置子窗口
	*/
	int OnSetChildView(WParam wParam, LParam lParam);
private:
	std::vector<LabelUiBase*>	m_childList;
	int		m_iScrollLeft = 0;
	int		m_iScrollTop = 0;
	int		m_iScrollWidth = 20;
	int		m_scrollHeight = 0;
	int		m_scrollRange = 0;
	int		m_scrollStartPos = 0;
	
	bool	m_showScroll = false;
	double	m_scrollPercentage = 0;//percentage
	int		m_totalWidgetHeight = 0;
	ScrollState		m_scrollState = SCROLL_NONE;
};


