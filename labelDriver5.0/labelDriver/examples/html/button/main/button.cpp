// ./about/About.cpp : 实现文件
//
#include "button.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include <QFileDialog>
#include "labelDeviceBase.hpp"

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(Button, LabelUiBase)
END_OSS_MESSAGE_MAP()

Button::Button(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_button = new QPushButton(this);

	QObject::connect(m_button, SIGNAL(clicked()), this, SLOT(OnClicked()));
}

Button::~Button()
{
	//不能删除
	//m_scanBtn
}


/**
	 *      初始化实例的方法
	 */
bool Button::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	char acText[100];
	OssGetProfileByJson(initJson, "text", "click", acText, sizeof(acText));
	m_button->setText(acText);

	int fontSize = OssGetProfileByJson(initJson, "fontSize", 0);
	if (fontSize > 0)
	{
		m_button->setFont(QFont("宋体", fontSize));
	}

	return true;
}

/**
*      逆初始化方法
*/
bool Button::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      开始主线程
	*/
bool Button::DeviceStart()
{
	if (!LabelUiBase::DeviceStart())
	{
		return false;
	}

	m_toDevice = GetDeviceById(m_property["to"].asCString());
	if (m_toDevice == nullptr)
	{
		WriteLog("toDevice is nullptr:%s\n",m_property["to"].asCString());
	}

	return true;
}

/**
 *      停止主线程
*/
bool Button::DeviceStop()
{
	if (!LabelUiBase::DeviceStop())
	{
		return false;
	}

	return true;
}

/**
	 *      窗口改变尺寸
	 */
void Button::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();
	
	if (m_button)
	{
		m_button->move(0, 0);
		m_button->resize(cx, cy);
	}
}

/**
	 *		浏览文件
	 */
void Button::OnClicked()
{
	if (m_toDevice == nullptr)
	{
		return;
	}

	m_toDevice->SendCommand(m_property["toMsg"].asCString()
		, (WParam)m_property["wparam"].asCString()
		, (LParam)m_property["lparam"].asCString()
	);
}

static OssVersion g_version={
	"V5.0.0.0",
	"button",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create button ui driver wmissing 2024.12.21\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(Button)

