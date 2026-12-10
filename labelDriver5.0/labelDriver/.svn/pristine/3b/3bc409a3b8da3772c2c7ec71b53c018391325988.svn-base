// ./gridBox/GridBox.cpp : 多宫格容器 UI 驱动
//
#include "gridBox.h"
#include <ossDir.h>
#include <ossString.h>
#include <ossList.h>
#include "labelDeviceBase.hpp"
#include <cmath>

BEGIN_OSS_MESSAGE_MAP(GridBox, LabelUiBase)
	OSS_COMMAND("addSubWidget", GridBox::OnAddSubWidget)
	OSS_COMMAND("removeSubWidget", GridBox::OnRemoveSubWidget)
END_OSS_MESSAGE_MAP()

GridBox::GridBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
	:LabelUiBase(pParentDdfwUi, pParentDevice)
{
}

GridBox::~GridBox()
{
}

/**
 *      初始化实例的方法
 */
bool GridBox::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	//行列数可选：都不配置时按子窗口数量自动推算
	m_rows = m_property["rows"].asInt();
	m_cols = m_property["cols"].asInt();
	if (m_rows < 0)
	{
		m_rows = 0;
	}
	if (m_cols < 0)
	{
		m_cols = 0;
	}

	//宫格之间的留白：hSpace 左右间隔，vSpace 上下间隔
	m_hSpace = m_property["hSpace"].asInt();
	m_vSpace = m_property["vSpace"].asInt();
	if (m_hSpace < 0)
	{
		m_hSpace = 0;
	}
	if (m_vSpace < 0)
	{
		m_vSpace = 0;
	}

	return true;
}

/**
*      逆初始化方法
*/
bool GridBox::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
 *      窗口改变尺寸
 */
void GridBox::resizeEvent(QResizeEvent* event)
{
	adjustSubWidgetByGrid(width(), height());
}

/**
 *		按宫格调整子窗口位置与大小
 */
void GridBox::adjustSubWidgetByGrid(int cx, int cy)
{
	if (m_childList.size() == 0 || cx <= 0 || cy <= 0)
	{
		return;
	}

	//隐藏的子窗口不占格子
	std::vector<LabelUiBase*> visibleWidgets;
	for (size_t i = 0; i < m_childList.size(); i++)
	{
		LabelUiBase* pSubWidget = m_childList[i];
		const char* show = pSubWidget->GetProperty()["show"].asCString();
		if (show != nullptr && strcmp(show, "hidden") == 0)
		{
			pSubWidget->move(0, 0);
			pSubWidget->resize(0, 0);
			continue;
		}
		visibleWidgets.push_back(pSubWidget);
	}

	int count = (int)visibleWidgets.size();
	if (count == 0)
	{
		return;
	}

	//确定行列数：优先使用配置，缺失的一侧按子窗口数量推算，都缺失时取接近正方形的排列
	int rows = m_rows;
	int cols = m_cols;
	if (rows <= 0 && cols <= 0)
	{
		cols = (int)ceil(sqrt((double)count));
		rows = (count + cols - 1) / cols;
	}
	else if (cols <= 0)
	{
		cols = (count + rows - 1) / rows;
	}
	else if (rows <= 0)
	{
		rows = (count + cols - 1) / cols;
	}

	//计算留白：间隔只放在格子之间，且不能把可用空间挤成负数
	int hSpace = (cols > 1) ? m_hSpace : 0;
	int vSpace = (rows > 1) ? m_vSpace : 0;
	if (cols > 1)
	{
		int maxSpace = (cx - cols) / (cols - 1);
		if (maxSpace < 0)
		{
			maxSpace = 0;
		}
		if (hSpace > maxSpace)
		{
			hSpace = maxSpace;
		}
	}
	if (rows > 1)
	{
		int maxSpace = (cy - rows) / (rows - 1);
		if (maxSpace < 0)
		{
			maxSpace = 0;
		}
		if (vSpace > maxSpace)
		{
			vSpace = maxSpace;
		}
	}

	//去掉间隔后的可用区域
	int availableWidth = cx - (cols - 1) * hSpace;
	int availableHeight = cy - (rows - 1) * vSpace;

	//按格子均分可用区域，余数用边界取整分摊，保证无缝且铺满
	int index = 0;
	for (int r = 0; r < rows && index < count; r++)
	{
		int y0 = r * vSpace + availableHeight * r / rows;
		int y1 = r * vSpace + availableHeight * (r + 1) / rows;

		for (int c = 0; c < cols && index < count; c++)
		{
			int x0 = c * hSpace + availableWidth * c / cols;
			int x1 = c * hSpace + availableWidth * (c + 1) / cols;

			//格的宽高完全由容器、行列数与间隔决定，忽略子窗口自身的宽高和最小/最大值
			visibleWidgets[index]->move(x0, y0);
			visibleWidgets[index]->resize(x1 - x0, y1 - y0);
			index++;
		}
	}
}

/**
 *      子窗口初始化
 */
void GridBox::onInitSubWidget(LabelUiBase* pSubWidget)
{
	m_childList.push_back(pSubWidget);
}

/**
 *      子窗口逆初始化
 */
void GridBox::onDeinitSubWidget(LabelUiBase* pSubWidget)
{
	//移除指定的窗口
	for (size_t i = 0; i < m_childList.size(); i++)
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
int GridBox::OnAddSubWidget(WParam wparam, LParam lparam)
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
int GridBox::OnRemoveSubWidget(WParam wparam, LParam lparam)
{
	LabelUiBase* pSubWidget = (LabelUiBase*)wparam;
	onDeinitSubWidget(pSubWidget);

	resizeEvent(nullptr);
	return MSG_OK;
}

static OssVersion g_version={
	"V5.0.0.0",
	"GridBox",
	"wjh",
	__DATE__" " __TIME__,
	"create grid box ui driver 2026.12.8\n"
	"\n\n"
};

LABEL_UI_ENTRY(GridBox)
