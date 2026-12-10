// ./about/About.cpp : 实现文件
//
#include "radioBox.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include "labelDeviceBase.hpp"

#define RADIO_BOX_UI_FLAG 2026418

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(RadioBox, LabelUiBase)
	OSS_COMMAND("getValue", RadioBox::OnGetValue)
END_OSS_MESSAGE_MAP()

RadioBox::RadioBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	this->setProperty("radioBox", RADIO_BOX_UI_FLAG);
	m_radioBtn = new QRadioButton(this);
}

RadioBox::~RadioBox()
{
	//不能释放
	//m_label
}


/**
	 *      初始化实例的方法
	 */
bool RadioBox::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	char acText[100];
	OssGetProfileByJson(initJson, "text", "", acText, sizeof(acText));
	m_radioBtn->setText(acText);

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
bool RadioBox::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	*      判断当前窗口是否为isRadioBox类对象
	*/
bool RadioBox::isRadioBox(QWidget* pWidget)
{
	QVariant labelUiFlag = pWidget->property("radioBox");
	if (labelUiFlag.toInt() == RADIO_BOX_UI_FLAG)
	{
		return true;
	}

	return false;
}

/**
	 *      窗口改变尺寸
	 */
void RadioBox::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();

	if (m_radioBtn)
	{
		m_radioBtn->move(0, 0);
		m_radioBtn->resize(cx, cy);

		m_radioBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

		char acStyle[500];
		OssSnprintf(acStyle, sizeof(acStyle), R"(
			QRadioButton{
				font-size: %dpx;              /* 字体大小 */
				spacing: 20px;               /* 圆圈与文字的间距 */
			}
			QRadioButton::indicator{
				width: %dpx;
				height: %dpx;
				border-radius: 99px;
				border: 3px solid #444;
			}
			QRadioButton::indicator:checked{
				background: #0066cc;
				border: 3px solid #004488;
			}
		)",cy/4,cy/6,cy/6);
		m_radioBtn->setStyleSheet(acStyle);

	}
}

int RadioBox::OnGetValue(WParam wParam, LParam lParam)
{
	if (!m_radioBtn->isChecked())
	{
		return MSG_OK;
	}

	OssJson& values = *(OssJson*)wParam;
	values.Push(m_property["value"].asCString());
	return MSG_OK;
}

static OssVersion g_version={
	"V5.0.0.0",
	"radioBox",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create radioBox ui driver wmissing 2026.4.18\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(RadioBox)

