// ./about/About.cpp : 实现文件
//
#include "lineInput.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include "labelDeviceBase.hpp"

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(LineInput, LabelUiBase)
	OSS_COMMAND("setText", LineInput::OnSetText)
	OSS_COMMAND("getText", LineInput::OnGetText)
END_OSS_MESSAGE_MAP()

LineInput::LineInput(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_edit = new QLineEdit(this);

	QObject::connect(m_edit, SIGNAL(editingFinished()), this, SLOT(OnEditFinished()));
}

LineInput::~LineInput()
{
	//不能删除
	//m_edit
}


/**
	 *      初始化实例的方法
	 */
bool LineInput::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	char acText[100];
	OssGetProfileByJson(initJson, "text", "", acText, sizeof(acText));
	m_edit->setText(acText);

	int fontSize = OssGetProfileByJson(initJson, "fontSize", 0);
	if (fontSize > 0)
	{
		m_edit->setFont(QFont("宋体", fontSize));
	}
	return true;
}

/**
*      逆初始化方法
*/
bool LineInput::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      开始主线程
	*/
bool LineInput::DeviceStart()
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
 *      停止主线程
*/
bool LineInput::DeviceStop()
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
void LineInput::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();

	if (m_edit)
	{
		m_edit->move(0, 0);
		m_edit->resize(cx, cy);
	}
}

/**
		*		设置Text
		*/
int LineInput::OnSetText(WParam wParam, LParam lParam)
{
	const char* text = (const char*)wParam;
	if (m_edit == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	m_edit->setText(text);
	sendToReceiver(text);
	return MSG_OK;
}

/**
	 *		获取text
	 */
int LineInput::OnGetText(WParam wParam, LParam lParam)
{
	QString strText = m_edit->text();
	strText.trimmed();

	std::string& text = *(std::string*)wParam;
	text = strText.toStdString();

	return MSG_OK;
}

/**
	 *		浏览文件
	 */
void LineInput::OnEditFinished()
{
	QString strText = m_edit->text();
	//WriteLog("editing finished:%s\n",strText.toStdString().c_str());

	sendToReceiver(strText.toStdString().c_str());
}

void LineInput::sendToReceiver(const char* text)
{
	if (m_toDevice == nullptr)
	{
		return;
	}

	m_toDevice->SendCommand(m_property["toMsg"].asCString()
		, (WParam)text, this);
}

static OssVersion g_version={
	"V5.0.0.0",
	"lineInput",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create lineInput ui driver wmissing 2024.11.13\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(LineInput)

