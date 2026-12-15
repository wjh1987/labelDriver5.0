// ./about/About.cpp : 实现文件
//
#include "verticalBox.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include "labelDeviceBase.hpp"


VerticalBox::VerticalBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
	:LabelUiBase(pParentDdfwUi, pParentDevice)
{
	//设置监听鼠标消息
	setMouseTracking(true);
}

VerticalBox::~VerticalBox()
{
}


/**
	 *      初始化实例的方法
	 */
bool VerticalBox::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	//上下子窗口之间的留白
	m_vSpace = m_property["vSpace"].asInt();
	if (m_vSpace < 0)
	{
		m_vSpace = 0;
	}

	return true;
}

/**
*      逆初始化方法
*/
bool VerticalBox::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      窗口改变尺寸
	 */
void VerticalBox::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();

	if (m_childList.size() == 0 || cx <= 0 || cy <= 0)
	{
		return;
	}

	//scroll bar
	bool scrollBar = m_property["scrollBar"].asBool();

	if (scrollBar)
	{
		adjustSubWidgetByScroll(cx, cy);
	}
	else
	{
		adjustSubWidgetByFixed(cx, cy);
	}


}
/**
	 *		按固定窗口大小调整子窗口(无滚动条的情况)
	 */
void VerticalBox::adjustSubWidgetByFixed(int cx, int cy)
{
	int count = m_childList.size();
	cy -= (count - 1) * m_vSpace;
	std::vector<int> childHeights(count, 0);
	std::vector<int> weights(count, 1);
	std::vector<bool> isFixed(count, false);

	int averageHeight = cy / count;
	double totalWeight = 0.0;

	//读取每个子窗口的权重和范围限制
	for (int i = 0; i < count; i++)
	{
		const OssJson& property = m_childList[i]->GetProperty();
		const char* show = property["show"].asCString();
		if (show != nullptr && strcmp(show, "hidden") == 0)
		{
			//隐藏项不参与分配
			isFixed[i] = true;
			weights[i] = 0;
			childHeights[i] = 0;
			continue;
		}

		int weight = property["height"].asInt();
		if (weight <= 0)
		{
			weight = averageHeight;
		}
		weights[i] = weight;
		totalWeight += weight;
	}

	//第一次分配,先让所有子窗口按比例参与分配，分配后超出限制的按最高/最低值固定
	bool changed = false;
	for (size_t i = 0; i < count; i++)
	{
		//已经固定住，说明是隐藏窗口
		if (isFixed[i])
		{
			continue;
		}

		int height = cy * weights[i] / totalWeight;

		const OssJson& property = m_childList[i]->GetProperty();
		int minHeight = property["minHeight"].asInt();
		int maxHeight = property["maxHeight"].asInt();

		if (minHeight > 0 && height < minHeight)
		{
			height = minHeight;
			isFixed[i] = true;
			changed = true;
		}

		if (maxHeight > 0 && height > maxHeight)
		{
			height = maxHeight;
			isFixed[i] = true;
			changed = true;
		}

		childHeights[i] = height;
	}

	if (changed)
	{
		//可用高度 = 整体高度去除已固定的大小
		totalWeight = 0;
		int availableHeight = cy;
		for (size_t i = 0; i < count; i++)
		{
			if (isFixed[i])
			{
				availableHeight -= childHeights[i];
				continue;
			}
			totalWeight += weights[i];
		}

		for (size_t i = 0; i < count; i++)
		{
			if (isFixed[i])
			{
				continue;
			}
			childHeights[i] = weights[i] * availableHeight / totalWeight;
		}
	}

	//调整位置和大小
	int y = 0;
	for (int i = 0; i < count; i++)
	{
		int height = childHeights[i];
		if (height <= 0)
		{
			m_childList[i]->move(0, y);
			m_childList[i]->resize(0, 0);
			continue;
		}

		m_childList[i]->move(0, y);
		m_childList[i]->resize(cx, height);
		y += height + m_vSpace;
	}
}

/**
 *		按不固定窗口调整大小(有滚动条的情况)
 */
void VerticalBox::adjustSubWidgetByScroll(int cx, int cy)
{
	//平均每个的高度
	int iAverHeight = cy / m_childList.size();
	std::vector<int> childHeights;
	int totalHeight = 0;

	for (int i = 0; i < m_childList.size(); i++)
	{
		const OssJson& property = m_childList[i]->GetProperty();
		int width = property["width"].asInt();
		int height = property["height"].asInt();
		if (width <= 0)
		{
			width = cx;
		}

		//计算宽高
		if (width <= 0 || height <= 0)
		{
			//不能缩放，原先的大小不知道
			width = cx;
			height = iAverHeight;
		}
		else
		{
			//缩放大小
			height = height * cx / width;
			width = cx;
		}

		//判断宽高是否超过最小最大
		int iMinWidth = property["minWidth"].asInt();
		int iMinHeight = property["minHeight"].asInt();
		int iMaxWidth = property["maxWidth"].asInt();
		int iMaxHeight = property["maxHeight"].asInt();

		if (iMinWidth > 0 && width < iMinWidth)
		{
			width = iMinWidth;
		}

		if (iMinHeight > 0 && height < iMinHeight)
		{
			height = iMinHeight;
		}

		if (iMaxWidth > 0 && width > iMaxWidth)
		{
			width = iMaxWidth;
		}
		if (iMaxHeight > 0 && height > iMaxHeight)
		{
			height = iMaxHeight;
		}

		childHeights.push_back(height);
		totalHeight += height;
	}

	if (totalHeight > cy)
	{
		cx = cx - m_iScrollWidth;
		m_iScrollLeft = cx;
		m_showScroll = true;
	}
	else
	{
		m_showScroll = false;
	}

	//调整滚动条位置和窗口
	m_scrollHeight = cy * cy / totalHeight;	//滚动条的高度
	m_scrollRange = (cy - m_scrollHeight);		//可滑动的范围
	m_iScrollTop = m_scrollRange * m_scrollPercentage;
	m_totalWidgetHeight = totalHeight;

	int x = 0;
	int y = -(totalHeight - cy) * m_scrollPercentage;
	for (int i = 0; i < m_childList.size(); i++)
	{
		//调整位置
		m_childList[i]->move(x, y);
		m_childList[i]->resize(cx, childHeights[i]);
		y += childHeights[i];
	}
}

void VerticalBox::paintEvent(QPaintEvent* event)
{
	LabelUiBase::paintEvent(event);

	QPainter painter(this);

	//只显示滚动条，如果不要求显示，则直接返回
	if (!m_showScroll)
	{
		return;
	}

	painter.fillRect(m_iScrollLeft, 0, m_iScrollWidth, height(), QColor(240, 240, 240));

	QColor scrollColor;
	switch (m_scrollState)
	{
	case SCROLL_NONE:
		scrollColor = QColor(190, 190, 190);
		break;
	case SCROLL_ON:
		scrollColor = QColor(168, 168, 168);
		break;
	case SCROLL_CLICKED:
		scrollColor = QColor(120, 120, 120);
		break;
	default:
		scrollColor = QColor(190, 190, 190);
		break;
	}

	painter.fillRect(m_iScrollLeft, m_iScrollTop, m_iScrollWidth, m_scrollHeight, scrollColor);
}

void VerticalBox::mouseMoveEvent(QMouseEvent* ev)
{
	int posX = ev->x();
	int posY = ev->y();

	if (m_scrollState == SCROLL_CLICKED)
	{
		m_iScrollTop = posY + m_scrollStartPos;
		if (m_iScrollTop < 0)
		{
			m_iScrollTop = 0;
		}
		else if (m_iScrollTop > m_scrollRange)
		{
			m_iScrollTop = m_scrollRange;
		}

		m_scrollPercentage = 1.0 * m_iScrollTop / m_scrollRange;

		int x = 0;
		int y = -(m_totalWidgetHeight - height()) * m_scrollPercentage;
		for (int i = 0; i < m_childList.size(); i++)
		{
			//调整位置
			m_childList[i]->move(x, y);
			y += m_childList[i]->height();
		}

		this->repaint();
		return;
	}

	if (posX > m_iScrollLeft && posX < m_iScrollLeft + m_iScrollWidth
		&& posY > m_iScrollTop && posY < m_iScrollTop + m_scrollHeight
		)
	{
		m_scrollState = SCROLL_ON;
	}
	else
	{
		m_scrollState = SCROLL_NONE;
	}

	this->repaint();
}

void VerticalBox::focusOutEvent(QFocusEvent* e)
{
	m_scrollState = SCROLL_NONE;
	this->repaint();
}

void VerticalBox::mousePressEvent(QMouseEvent* event)
{
	int posX = event->x();
	int posY = event->y();

	if (posX > m_iScrollLeft && posX < m_iScrollLeft + m_iScrollWidth
		&& posY > m_iScrollTop && posY < m_iScrollTop + m_scrollHeight
		)
	{
		m_scrollState = SCROLL_CLICKED;
		m_scrollStartPos = m_iScrollTop - posY;//top + (cur - start) = cur + (top - start)
	}
	else
	{
		m_scrollState = SCROLL_NONE;
	}

	this->repaint();
}

void VerticalBox::mouseReleaseEvent(QMouseEvent* event)
{
	m_scrollState = SCROLL_NONE;
	mouseMoveEvent(event);
}

/**
	 *      子窗口初始化
	 */
void VerticalBox::onInitSubWidget(LabelUiBase* pSubWidget)
{
	m_childList.push_back(pSubWidget);
}

/**
 *      子窗口逆初始化
 */
void VerticalBox::onDeinitSubWidget(LabelUiBase* pSubWidget)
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
	"VerticalBox",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create tab ui driver wmissing 2023.10.22\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(VerticalBox)

