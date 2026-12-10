// ./about/About.cpp : 实现文件
//
#include "pageViewUi.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include "labelDeviceBase.hpp"

#define BTN_WIDTH  200
#define BTN_HEIGHT	40

PageViewUi::PageViewUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_preButton = new QPushButton("上一步", this);
	m_nextButton = new QPushButton("下一步", this);

	connect(m_preButton, &QPushButton::clicked, this, &PageViewUi::onShowPrePage);
	connect(m_nextButton, &QPushButton::clicked, this, &PageViewUi::onShowNextPage);
}

PageViewUi::~PageViewUi()
{
}

/**
	*      窗口改变尺寸
	*/
void PageViewUi::resizeEvent(QResizeEvent* event)
{
	for (int i = 0; i < m_subPages.size(); i++)
	{
		m_subPages[i]->move(0, 0);
		m_subPages[i]->resize(width(), height() - BTN_HEIGHT);
	}

	m_preButton->move(width() - BTN_WIDTH * 2, height() - BTN_HEIGHT);
	m_preButton->resize(BTN_WIDTH, BTN_HEIGHT);
	m_nextButton->move(width() - BTN_WIDTH , height() - BTN_HEIGHT);
	m_nextButton->resize(BTN_WIDTH, BTN_HEIGHT);
}

/**
	*      子窗口初始化
	*/
void PageViewUi::onInitSubWidget(LabelUiBase* pSubWidget)
{
	m_subPages.push_back(pSubWidget);
	pSubWidget->move(0, 0);
	pSubWidget->resize(width(), height() - BTN_HEIGHT);
	showCurrentPage(m_iCurrentPage);
}

/**
	*      子窗口逆初始化
	*/
void PageViewUi::onDeinitSubWidget(LabelUiBase* pSubWidget)
{
	for (int i=0;i< m_subPages.size();i++)
	{
		if (m_subPages[i] == pSubWidget)
		{
			m_subPages.erase(m_subPages.begin() + i);
			break;
		}
	}
}

/**
	 *		显示当前界面
	 */
void PageViewUi::showCurrentPage(int page)
{
	if (page < 0)
	{
		page = 0;
	}
	if (page >= m_subPages.size()-1)
	{
		page = m_subPages.size()-1;
	}
	
	for (int i = 0; i < m_subPages.size(); i++)
	{
		if (page == i)
		{
			m_subPages[i]->show();
		}
		else
		{
			m_subPages[i]->hide();
		}
	}
	m_iCurrentPage = page;

	if (m_subPages.size() <= 1)
	{
		m_preButton->setEnabled(false);
		m_nextButton->setEnabled(false);
	}
	else if (m_iCurrentPage == 0)
	{
		m_preButton->setEnabled(false);
		m_nextButton->setEnabled(true);
	}
	else if (m_iCurrentPage == m_subPages.size() - 1)
	{
		m_preButton->setEnabled(true);
		m_nextButton->setEnabled(false);
	}
}

/**
	 *		显示上一页
	 */
void PageViewUi::onShowPrePage()
{
	showCurrentPage(m_iCurrentPage-1);
}

/**
 *		显示下一页
 */
void PageViewUi::onShowNextPage()
{
	showCurrentPage(m_iCurrentPage + 1);
}

//LRESULT PageViewUi::OnGetBtnTextRsp(WParam WParam,LPARAM lParam)
//{
//	//判断是否为超时反馈
//	if (WParam == NULL)
//	{
//		WriteLog(LOG_PRIORITY_ERROR,"获取按钮信息超时\n");
//		return NULL;
//	}
//
//	OssJson     &root = *((OssJson*)WParam);
//	OssJson &msg = root["msg"];
//	OssJson &result = msg["result"];
//	OssJson &preText = msg["preText"];
//	OssJson &nextText = msg["nextText"];
//	OssJson &preClose = msg["preClose"];
//	OssJson &nextClose = msg["nextClose"];
//
//	if (msg.ValueType() != JSON_OBJ_VAL || result.ValueType() != JSON_STRING_VAL 
//		|| preText.ValueType() != JSON_STRING_VAL || nextText.ValueType() != JSON_STRING_VAL
//		|| preClose.ValueType() != JSON_INT_VAL || nextClose.ValueType() != JSON_INT_VAL)
//	{
//		WriteLog(LOG_PRIORITY_ERROR,"获取按钮信息的反馈参数错误\n");
//		return NULL;
//	}
//
//	m_preBtn.SetWindowText(preText.asCString());
//	m_nextBtn.SetWindowText(nextText.asCString());
//	m_preBtnClose = preClose.asInt();
//	m_nextBtnClose = nextClose.asInt();
//	
//	return NULL;
//}

static OssVersion g_version={
	"V5.0.0.0",
	"pageViewUi",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create page view ui driver.wmissing 2023.08.19\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(PageViewUi)
