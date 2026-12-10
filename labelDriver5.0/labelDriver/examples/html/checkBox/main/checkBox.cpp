// ./about/About.cpp : 实现文件
//
#include "checkBox.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include "labelDeviceBase.hpp"

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(CheckBox, LabelUiBase)
END_OSS_MESSAGE_MAP()

CheckBox::CheckBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_checkBox = new QCheckBox(this);

	QObject::connect(m_checkBox, SIGNAL(stateChanged(int)), this, SLOT(OnStateChanged(int)));
}

CheckBox::~CheckBox()
{
	//不能释放
	//m_label
}


/**
	 *      初始化实例的方法
	 */
bool CheckBox::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	char acText[100];
	OssGetProfileByJson(initJson, "text", "", acText, sizeof(acText));
	m_checkBox->setText(acText);

	//OssGetProfileByJson(initJson, "align", "left", acText, sizeof(acText));
	//if (strcmp(acText,"left") ==0)
	//{
	//	m_checkBox->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
	//}
	//else if (strcmp(acText, "right") == 0)
	//{
	//	m_checkBox->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	//}
	//else
	//{
	//	m_checkBox->setAlignment(Qt::AlignCenter | Qt::AlignVCenter);
	//}
	
	return true;
}

/**
*      逆初始化方法
*/
bool CheckBox::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      开始主线程
	*/
bool CheckBox::DeviceStart()
{
	if (!LabelUiBase::DeviceStart())
	{
		return false;
	}

	m_toDevice = GetDeviceById(m_property["to"].asCString());
	if (m_toDevice == nullptr)
	{
		WriteLog("toDevice is nullptr:%s\n", m_property["to"].asCString());
	}

	return true;
}

/**
	 *      窗口改变尺寸
	 */
void CheckBox::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();

	if (m_checkBox)
	{
		m_checkBox->move(0, 0);
		m_checkBox->resize(cx, cy);
	}
}

/**
	 *		选中状态变化后向指定设备发送消息，wparam 为当前选中状态
	 */
void CheckBox::OnStateChanged(int state)
{
	if (m_toDevice == nullptr)
	{
		return;
	}

	//wparam：1 选中，0 未选中
	WParam checked = (WParam)(m_checkBox->isChecked() ? 1 : 0);

	m_toDevice->SendCommand(m_property["toMsg"].asCString()
		, checked
		, (LParam)m_property["lparam"].asCString()
	);
}

static OssVersion g_version={
	"V5.0.0.0",
	"checkBox",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create checkBox ui driver wmissing 2026.4.18\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(CheckBox)

