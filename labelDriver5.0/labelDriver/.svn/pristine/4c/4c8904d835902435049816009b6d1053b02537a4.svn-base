// ./about/About.cpp : 实现文件
//
#include "radioGroup.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include "labelDeviceBase.hpp"
#include <QRadioButton>

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(RadioGroup, LabelUiBase)
	OSS_COMMAND("getValue", RadioGroup::OnGetValue)
END_OSS_MESSAGE_MAP()

RadioGroup::RadioGroup(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_group = new QButtonGroup(this);
}

RadioGroup::~RadioGroup()
{
	//不能释放
	//m_label
}


/**
	 *      初始化实例的方法
	 */
bool RadioGroup::DeviceInit(OssJson& initJson)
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
bool RadioGroup::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

bool RadioGroup::DeviceStart()
{
	addChildRadioBox(this);
	
	return LabelUiBase::DeviceStart();
}

bool RadioGroup::DeviceStop()
{
	return LabelUiBase::DeviceStop();
}

/**
	*      判断当前窗口是否为isRadioBox类对象
	*/
#define RADIO_BOX_UI_FLAG 2026418
static bool isRadioBox(QWidget* pWidget)
{
	QVariant labelUiFlag = pWidget->property("radioBox");
	if (labelUiFlag.toInt() == RADIO_BOX_UI_FLAG)
	{
		return true;
	}

	return false;
}
/**
	 *		将所有子窗口的radioBox添加到
	 */
void RadioGroup::addChildRadioBox(QWidget* parent)
{
	const auto& list = parent->children(); // QObjectList
	for (auto* obj : list)
	{
		auto* w = qobject_cast<QWidget*>(obj);
		if (w == nullptr)
		{
			continue;
		}
		if (isRadioBox(w))
		{
			auto& radioWindow = w->children();
			if (radioWindow.size() == 1)
			{
				auto* radio = qobject_cast<QRadioButton*>(radioWindow[0]);
				m_group->addButton(radio);

				LabelUiBase* pLabel = (LabelUiBase*)w;
				m_radios.push_back(pLabel);
			}
		}
		else
		{
			addChildRadioBox(w);
		}
	}
}

/**
	 *      窗口改变尺寸
	 */
void RadioGroup::resizeEvent(QResizeEvent* event)
{
	if (m_childList.size() == 0)
	{
		return;
	}
	int cx = width()/ m_childList.size();
	int cy = height();

	double x =0;
	for (size_t i = 0; i < m_childList.size(); i++)
	{
		m_childList[i]->move(cx * i, 0);
		m_childList[i]->resize(cx, cy);
	}
}

/**
	 *      子窗口初始化
	 */
void RadioGroup::onInitSubWidget(LabelUiBase* pSubWidget)
{
	m_childList.push_back(pSubWidget);
}

/**
 *      子窗口逆初始化
 */
void RadioGroup::onDeinitSubWidget(LabelUiBase* pSubWidget)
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
	 *		获取值
	 */
int RadioGroup::OnGetValue(WParam wParam, LParam lParam)
{
	for (size_t i = 0; i < m_radios.size(); i++)
	{
		m_radios[i]->SendCommand("getValue", wParam, lParam);
	}

	return MSG_OK;
}

static OssVersion g_version={
	"V5.0.0.0",
	"radioGroup",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create radioGroup ui driver wmissing 2026.4.18\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(RadioGroup)

