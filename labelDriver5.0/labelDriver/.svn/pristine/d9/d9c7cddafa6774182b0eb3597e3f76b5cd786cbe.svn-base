// ./about/About.cpp : 实现文件
//
#include "toolsGroup.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include "labelDeviceBase.hpp"


ToolsGroup::ToolsGroup(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
	:LabelUiBase(pParentDdfwUi, pParentDevice)
{
	//设置监听鼠标消息
	setMouseTracking(true);
}

ToolsGroup::~ToolsGroup()
{
}


/**
	 *      初始化实例的方法
	 */
bool ToolsGroup::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	return true;
}

/**
*      逆初始化方法
*/
bool ToolsGroup::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      窗口改变尺寸
	 */
void ToolsGroup::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();

	if (m_childList.size() == 0 || cx <= 0 || cy <= 0)
	{
		return;
	}

	adjustSubWidgetByFixed(cx, cy);
}
/**
	 *		按固定窗口大小调整子窗口(无滚动条的情况)
	 */
void ToolsGroup::adjustSubWidgetByFixed(int cx, int cy)
{
	if (m_childList.size() == 0)
	{
		return;
	}

	int row = ceil(sqrt(m_childList.size()));
	int col = (m_childList.size() + row/2) / row ;

	//
	int iHeight = cy / row;
	int iWidth = cx / col;
	int x = 0;
	int y = 0;

	for (int i = 0; i < m_childList.size(); i++)
	{
		//调整位置
		m_childList[i]->move(x, y);
		m_childList[i]->resize(iWidth, iHeight);
		x += iWidth;
		if (x + iWidth >= cx)
		{
			x = 0;
			y += iHeight;
		}
	}
}

void ToolsGroup::paintEvent(QPaintEvent* event)
{
	LabelUiBase::paintEvent(event);

	QPainter painter(this);
}

void ToolsGroup::mouseMoveEvent(QMouseEvent* ev)
{
	int posX = ev->x();
	int posY = ev->y();

	this->repaint();
}

void ToolsGroup::focusOutEvent(QFocusEvent* e)
{
	this->repaint();
}

void ToolsGroup::mousePressEvent(QMouseEvent* event)
{
	int posX = event->x();
	int posY = event->y();


	this->repaint();
}

void ToolsGroup::mouseReleaseEvent(QMouseEvent* event)
{
	mouseMoveEvent(event);
}

/**
	 *      子窗口初始化
	 */
void ToolsGroup::onInitSubWidget(LabelUiBase* pSubWidget)
{
	m_childList.push_back(pSubWidget);
}

/**
 *      子窗口逆初始化
 */
void ToolsGroup::onDeinitSubWidget(LabelUiBase* pSubWidget)
{
	//移除指定的窗口
	for (int i = 0; i < m_childList.size(); i++)
	{
		if (m_childList[i] == pSubWidget)
		{
			m_childList.erase(m_childList.begin() + i);
			break;
		}
	}
}

static OssVersion g_version = {
	"V5.0.0.0",
	"toolsGroup",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create toolsGroup ui driver wmissing 2024.4.13\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(ToolsGroup)

