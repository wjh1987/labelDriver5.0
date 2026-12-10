// ./about/About.cpp : 实现文件
//
#include "label.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include "labelDeviceBase.hpp"

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(Label, LabelUiBase)
	OSS_COMMAND("setText", Label::OnSetText)
END_OSS_MESSAGE_MAP()

Label::Label(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_label = new QLabel(this);
}

Label::~Label()
{
	//不能释放
	//m_label
}


/**
	 *      初始化实例的方法
	 */
bool Label::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	char acText[100];
	OssGetProfileByJson(initJson, "text", "", acText, sizeof(acText));
	m_label->setText(acText);

	OssGetProfileByJson(initJson, "align", "left", acText, sizeof(acText));
	if (strcmp(acText,"left") ==0)
	{
		m_label->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
	}
	else if (strcmp(acText, "right") == 0)
	{
		m_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	}
	else
	{
		m_label->setAlignment(Qt::AlignCenter | Qt::AlignVCenter);
	}

	int fontSize = OssGetProfileByJson(initJson, "fontSize", 0);
	if (fontSize > 0)
	{
		m_label->setFont(QFont("宋体", fontSize));
	}
	
	return true;
}

/**
*      逆初始化方法
*/
bool Label::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      窗口改变尺寸
	 */
void Label::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();

	if (m_label)
	{
		m_label->move(0, 0);
		m_label->resize(cx, cy);
	}
}

/**
	 *		设置label显示的文字
	 *@wParam		文字字符串地址(const char*)
	 */
int Label::OnSetText(WParam wParam, LParam lParam)
{
	(void)lParam;
	if (m_label == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	const char* text = reinterpret_cast<const char*>(wParam);
	m_label->setText(text != nullptr ? QString::fromUtf8(text) : QString());
	return MSG_OK;
}

static OssVersion g_version={
	"V5.0.0.0",
	"label",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create label ui driver wmissing 2024.11.13\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(Label)

