// ./about/About.cpp : 实现文件
//

#include "titleUi.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include "labelDeviceBase.hpp"

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(TitleUi, LabelUiBase)
	OSS_COMMAND("setTitle", TitleUi::OnSetTitle)
END_OSS_MESSAGE_MAP()

TitleUi::TitleUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
	:LabelUiBase(pParentDdfwUi, pParentDevice)
	,m_strTitle("label device system")
{
	connect(this, SIGNAL(setTitleSig(QString)), this, SLOT(setTitle(QString)));

	setMaximumWidth(0);
	setMaximumHeight(0);
}
TitleUi::~TitleUi()
{

}

/**
	 *      初始化实例的方法
	 */
bool TitleUi::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	OssJson& title = initJson["body"];
	if (title.ValueType() == JSON_STRING_VAL)
	{
		m_strTitle = title.asCString();
	}

	setTitle(m_strTitle.GetString());

	return true;
}

/**
*      逆初始化方法
*/
bool TitleUi::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

void TitleUi::setTitle(QString title)
{
	QWidget* parentWidget = this;
	while (parentWidget->parentWidget())
	{
		parentWidget = parentWidget->parentWidget();
	}
	parentWidget->setWindowTitle(title);
}

/**
		*		设置标题
		*/
int TitleUi::OnSetTitle(WParam wParam, LParam lParam)
{
	char acTitle[300];

	OssSnprintf(acTitle, sizeof(acTitle), "%s-%s", m_strTitle.GetBuffer(0), (const char*)wParam);
	emit setTitleSig(QString(acTitle));
	return MSG_OK;
}

static OssVersion g_version={
	"V5.0.0.0",
	"titleUi",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create title label ui,wmissing 2021.08.16\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(TitleUi)


