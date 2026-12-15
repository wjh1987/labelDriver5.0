// ./about/About.cpp : 实现文件
//
#include "horizontalBox.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include "labelDeviceBase.hpp"


BEGIN_OSS_MESSAGE_MAP(HorizontalBox, LabelUiBase)
	OSS_COMMAND("addSubWidget", HorizontalBox::OnAddSubWidget)
	OSS_COMMAND("removeSubWidget", HorizontalBox::OnRemoveSubWidget)
	OSS_COMMAND("setCurrentSelect", HorizontalBox::OnSetCurrentSelect)
END_OSS_MESSAGE_MAP()

HorizontalBox::HorizontalBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
	:LabelUiBase(pParentDdfwUi, pParentDevice)
{

}

HorizontalBox::~HorizontalBox()
{
}


/**
	 *      初始化实例的方法
	 */
bool HorizontalBox::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	//左右子窗口之间的留白
	m_hSpace = m_property["hSpace"].asInt();
	if (m_hSpace < 0)
	{
		m_hSpace = 0;
	}

	return true;
}

/**
*      逆初始化方法
*/
bool HorizontalBox::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      窗口改变尺寸
	 */
void HorizontalBox::resizeEvent(QResizeEvent* event)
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
void HorizontalBox::adjustSubWidgetByFixed(int cx, int cy)
{
	int count = m_childList.size();
	cx -= (count - 1) * m_hSpace;
	std::vector<int> childWidths(count, 0);
	std::vector<int> weights(count, 1);
	std::vector<bool> isFixed(count, false);

	int averageWidth = cx / count;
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
			childWidths[i] = 0;
			continue;
		}

		int weight = property["width"].asInt();
		if (weight <= 0)
		{
			weight = averageWidth;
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

		int width = cx * weights[i] / totalWeight;

		const OssJson& property = m_childList[i]->GetProperty();
		int minWidth = property["minWidth"].asInt();
		int maxWidth = property["maxWidth"].asInt();

		if (minWidth > 0 && width < minWidth)
		{
			width = minWidth;
			isFixed[i] = true;
			changed = true;
		}

		if (maxWidth > 0 && width > maxWidth)
		{
			width = maxWidth;
			isFixed[i] = true;
			changed = true;
		}

		childWidths[i] = width;
	}

	if (changed)
	{
		//可用宽度 = 整体宽度去除已固定的大小
		totalWeight = 0;
		int availableWidth = cx;
		for (size_t i = 0; i < count; i++)
		{
			if (isFixed[i])
			{
				availableWidth -= childWidths[i];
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
			childWidths[i] = weights[i] * availableWidth / totalWeight;
		}
	}

	//调整位置和大小
	int x = 0;
	for (int i = 0; i < count; i++)
	{
		int width = childWidths[i];

		m_childList[i]->move(x, 0);
		m_childList[i]->resize(width, cy);
		x += width + m_hSpace;
	}
}

/**
 *		按不固定窗口调整大小(有滚动条的情况)
 */
void HorizontalBox::adjustSubWidgetByScroll(int cx, int cy)
{
	//平均每个的高度
	int iAverWidth = cx / m_childList.size();
	std::vector<int> childWidths;
	int totalWidth = 0;

	for (int i = 0; i < m_childList.size(); i++)
	{
		const OssJson& property = m_childList[i]->GetProperty();
		const char* show = property["show"].asCString();
		if (strcmp(show, "hidden") == 0)
		{
			childWidths.push_back(0);
			//totalWidth += 0;
			continue;
		}

		int width = property["width"].asInt();
		int height = property["height"].asInt();

		//计算宽高
		if (width <= 0 || height <= 0)
		{
			//不能缩放，原先的大小不知道
			width = iAverWidth;
			height = cy;
		}
		else
		{
			//缩放大小
			width = width * cy / height;
			height = cy;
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

		childWidths.push_back(width);
		totalWidth += width;
	}

	if (totalWidth > cx)
	{
		cy = cy - m_iScrollHeight;
		m_iScrollTop = cy;
		m_showScroll = true;

		//设置监听鼠标消息
		setMouseTracking(true);
	}
	else
	{
		m_scrollPercentage = 0;
		m_showScroll = false;
		//设置监听鼠标消息
		setMouseTracking(false);
	}

	//调整滚动条位置和窗口
	m_iScrollWidth = cx * cx / totalWidth;	//滚动条的高度
	m_iScrollRange = (cx - m_iScrollWidth);		//可滑动的范围
	m_iScrollLeft = m_iScrollRange * m_scrollPercentage;
	m_totalWidgetWidth = totalWidth;

	int x = -(totalWidth - cx) * m_scrollPercentage;
	int y = 0;
	for (int i = 0; i < m_childList.size(); i++)
	{
		//调整位置
		m_childList[i]->move(x, y);
		m_childList[i]->resize(childWidths[i], cy);
		x += childWidths[i];
	}
}

void HorizontalBox::paintEvent(QPaintEvent* event)
{
	LabelUiBase::paintEvent(event);

	QPainter painter(this);

	//只显示滚动条，如果不要求显示，则直接返回
	if (!m_showScroll)
	{
		return;
	}

	painter.fillRect(0, m_iScrollTop, width(), m_iScrollHeight, QColor(240, 240, 240));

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

	painter.fillRect(m_iScrollLeft, m_iScrollTop, m_iScrollWidth, m_iScrollHeight, scrollColor);
}

void HorizontalBox::mouseMoveEvent(QMouseEvent* ev)
{
	int posX = ev->x();
	int posY = ev->y();

	if (m_scrollState == SCROLL_CLICKED)
	{
		m_iScrollLeft = posX + m_iScrollStartPos;
		if (m_iScrollLeft < 0)
		{
			m_iScrollLeft = 0;
		}
		else if (m_iScrollLeft > m_iScrollRange)
		{
			m_iScrollLeft = m_iScrollRange;
		}

		m_scrollPercentage = 1.0 * m_iScrollLeft / m_iScrollRange;

		int x = -(m_totalWidgetWidth - width()) * m_scrollPercentage;
		int y = 0;
		for (int i = 0; i < m_childList.size(); i++)
		{
			//调整位置
			m_childList[i]->move(x, y);
			x += m_childList[i]->width();
		}

		this->repaint();
		return;
	}

	if (posX > m_iScrollLeft && posX < m_iScrollLeft + m_iScrollWidth
		&& posY > m_iScrollTop && posY < m_iScrollTop + m_iScrollHeight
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

void HorizontalBox::focusOutEvent(QFocusEvent* e)
{
	m_scrollState = SCROLL_NONE;
	this->repaint();
}

void HorizontalBox::mousePressEvent(QMouseEvent* event)
{
	int posX = event->x();
	int posY = event->y();

	if (posX > m_iScrollLeft && posX < m_iScrollLeft + m_iScrollWidth
		&& posY > m_iScrollTop && posY < m_iScrollTop + m_iScrollHeight
		)
	{
		m_scrollState = SCROLL_CLICKED;
		m_iScrollStartPos = m_iScrollLeft - posX;//left + (cur - start) = cur + (left - start)
	}
	else
	{
		m_scrollState = SCROLL_NONE;
	}

	this->repaint();
}

void HorizontalBox::mouseReleaseEvent(QMouseEvent* event)
{
	m_scrollState = SCROLL_NONE;
	mouseMoveEvent(event);
}

/**
	 *      子窗口初始化
	 */
void HorizontalBox::onInitSubWidget(LabelUiBase* pSubWidget)
{
	m_childList.push_back(pSubWidget);
}

/**
 *      子窗口逆初始化
 */
void HorizontalBox::onDeinitSubWidget(LabelUiBase* pSubWidget)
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

/**
	 *		新增子窗口
	 * *@wparam		(LabelUiBase*)子窗口指针
	 * *@lparam		暂时不用
	 */
int HorizontalBox::OnAddSubWidget(WParam wparam, LParam lparam)
{
	LabelUiBase* pSubWidget = (LabelUiBase*)wparam;

	onDeinitSubWidget(pSubWidget);
	onInitSubWidget(pSubWidget);

	resizeEvent(nullptr);
	return MSG_OK;
}

/**
 *		删除指定子窗口
 * *@wparam		(LabelUiBase*)子窗口指针
 * *@lparam		暂时不用
 */
int HorizontalBox::OnRemoveSubWidget(WParam wparam, LParam lparam)
{
	LabelUiBase* pSubWidget = (LabelUiBase*)wparam;
	onDeinitSubWidget(pSubWidget);

	resizeEvent(nullptr);
	return MSG_OK;
}

/**
	 *		设置当前选中的窗口
	 * *@wparam		(LabelUiBase*)当前选中的窗口
	 * *@lparam		暂时不用
	 */
int HorizontalBox::OnSetCurrentSelect(WParam wparam, LParam lparam)
{
	LabelUiBase* pCurrentSelect = (LabelUiBase*)wparam;

	QPoint pt(0, 0);
	pt = pCurrentSelect->mapToGlobal(pt);
	pt = this->mapFromGlobal(pt);
	QRect selectRect = pCurrentSelect->rect();
	selectRect.moveTo(pt);


	int x = -(m_totalWidgetWidth - width()) * m_scrollPercentage;
	int y = 0;
	if (selectRect.right() < 0)
	{
		x -= selectRect.left();
	}
	else if (selectRect.left() > width())
	{
		x -= (selectRect.right() - width());
	}
	m_scrollPercentage = 1.0 * (-x) / (m_totalWidgetWidth - width());
	m_iScrollLeft = m_iScrollRange * m_scrollPercentage;

	//调整子窗口的位置
	for (int i = 0; i < m_childList.size(); i++)
	{
		//调整位置
		m_childList[i]->move(x, y);
		x += m_childList[i]->width();
		if (pCurrentSelect == m_childList[i])
		{
			m_selectChildIndex = i;
		}
	}

	update();
	return MSG_OK;
}

/**
	 *		获取当前选中的窗口
	 * @selectWidget	选中的窗口，(LabelUiBase**)
	 * @selectWidgetIndex	选中窗口的序号(int*)
	 */
int HorizontalBox::OnGetCurrentSelect(WParam selectWidget, LParam selectWidgetIndex)
{
	if (m_selectChildIndex < 0 || m_selectChildIndex >= m_childList.size())
	{
		return MSG_EXECUTE_ERROR;
	}

	LabelUiBase** ppselectWidget = (LabelUiBase**)selectWidget;
	if (ppselectWidget)
	{
		*ppselectWidget = m_childList[m_selectChildIndex];
	}
	int* pselectWidgetIndex = (int*)selectWidgetIndex;
	if (pselectWidgetIndex)
	{
		*pselectWidgetIndex = m_selectChildIndex;
	}

	return MSG_OK;
}

static OssVersion g_version = {
	"V5.0.0.0",
	"HorizontalBox",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create tab ui driver wmissing 2023.10.26\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(HorizontalBox)

