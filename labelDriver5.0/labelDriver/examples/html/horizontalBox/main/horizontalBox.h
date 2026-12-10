#pragma once
#include "ossDll.h"
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>

#ifdef HTML_EXPORT
	#define HORIZONTAL_BOX_API  DLL_EXPORT
#else
	#define HORIZONTAL_BOX_API  DLL_IMPORT
#endif

enum ScrollState
{
	SCROLL_NONE,	//常规状态
	SCROLL_ON,		//鼠标在上面
	SCROLL_CLICKED,	//鼠标按住 
};

HORIZONTAL_BOX_API class HorizontalBox : public LabelUiBase
{
public:
	HorizontalBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~HorizontalBox();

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

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

	/**
	 *		新增子窗口
	 * *@wparam		(LabelUiBase*)子窗口指针
	 * *@lparam		暂时不用
	 */
	int OnAddSubWidget(WParam wparam, LParam lparam);

	/**
	 *		删除指定子窗口
	 * *@wparam		(LabelUiBase*)子窗口指针
	 * *@lparam		暂时不用
	 */
	int OnRemoveSubWidget(WParam wparam, LParam lparam);

	/**
	 *		设置当前选中的窗口
	 * *@wparam		(LabelUiBase*)当前选中的窗口
	 * *@lparam		暂时不用
	 */
	int OnSetCurrentSelect(WParam wparam, LParam lparam);

	/**
	 *		获取当前选中的窗口
	 * @selectWidget	选中的窗口，(LabelUiBase**)
	 * @selectWidgetIndex	选中窗口的序号(int*)
	 */
	int OnGetCurrentSelect(WParam selectWidget,LParam selectWidgetIndex);
public:
	/**
	 *		按固定窗口大小调整子窗口(无滚动条的情况)
	 */
	void adjustSubWidgetByFixed(int cx,int cy);

	/**
	 *		按不固定窗口调整大小(有滚动条的情况)
	 */
	void adjustSubWidgetByScroll(int cx,int cy);

private:
	std::vector<LabelUiBase*>	m_childList;

	//左右相邻子窗口之间的间隔（hSpace 配置，默认 0）
	int		m_hSpace = 0;
	int		m_selectChildIndex = -1;
	int		m_iScrollLeft = 0;
	int		m_iScrollTop = 0;
	int		m_iScrollWidth = 0;
	int		m_iScrollHeight = 20;
	int		m_iScrollRange = 0;
	int		m_iScrollStartPos = 0;
	
	bool	m_showScroll = false;
	double	m_scrollPercentage = 0;//percentage
	int		m_totalWidgetWidth = 0;
	ScrollState		m_scrollState = SCROLL_NONE;
};


