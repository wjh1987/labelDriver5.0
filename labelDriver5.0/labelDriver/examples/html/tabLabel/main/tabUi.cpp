// ./about/About.cpp : 实现文件
//
#include "tabUi.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include "labelDeviceBase.hpp"


tabUi::tabUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_tabControl = new QTabWidget(this);
	m_tabControl->setTabShape(QTabWidget::Triangular);
	m_tabControl->setTabPosition(QTabWidget::North);
}

tabUi::~tabUi()
{
}


/**
	 *      初始化实例的方法
	 */
bool tabUi::DeviceInit(OssJson& initJson)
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
bool tabUi::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      窗口改变尺寸
	 */
void tabUi::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();

	m_tabControl->resize(cx, cy);

	//if (cx == 0 || cy == 0)
	//{
	//	return;
	//}

	//QObjectList childlist = this->children(); //获取子类列表
	//int iChildNum = 0;
	//for (auto child : childlist)
	//{
	//	if (!child->isWidgetType())
	//	{
	//		continue;
	//	}

	//	QWidget* childWidget = (QWidget*)child;
	//	if (childWidget->maximumWidth() <= 0 || childWidget->maximumHeight() <= 0 || childWidget)
	//	{
	//		continue;
	//	}

	//	iChildNum++;
	//}

	//if (iChildNum == 0)
	//{
	//	return;
	//}

	//int iRow = (int)sqrt(iChildNum);
	//int iCol = (iChildNum + iRow - 1) / iRow;
	//int iWidth = cx / iCol;
	//int iHeight = cy / iRow;
	//int iIndex = 0;
	//int x = 0;
	//int y = 0;

	//for (auto child : childlist)
	//{
	//	if (!child->isWidgetType())
	//	{
	//		continue;
	//	}

	//	QWidget* childWidget = (QWidget*)child;
	//	if (childWidget->maximumWidth() <= 0 || childWidget->maximumHeight() <= 0)
	//	{
	//		continue;
	//	}

	//	childWidget->move(x, y);
	//	childWidget->resize(iWidth, iHeight);

	//	x += iWidth;
	//	if (x + (iWidth / 2) > cx)
	//	{
	//		x = 0;
	//		y += iHeight;
	//	}
	//}
}

/**
	 *      子窗口初始化
	 */
void tabUi::onInitSubWidget(LabelUiBase* pSubWidget)
{
	m_tabControl->insertTab(m_tabControl->count(), pSubWidget, pSubWidget->windowTitle());
}

/**
 *      子窗口逆初始化
 */
void tabUi::onDeinitSubWidget(LabelUiBase* pSubWidget)
{
	//移除指定的窗口
	for (int i = 0; i < m_tabControl->count(); i++)
	{
		if (m_tabControl->widget(i) == pSubWidget) 
		{
			m_tabControl->removeTab(i);
			break;
		}
	}
}

static OssVersion g_version={
	"V5.0.0.0",
	"tabUi",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create tab ui driver wmissing 2023.8.17\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(tabUi)

