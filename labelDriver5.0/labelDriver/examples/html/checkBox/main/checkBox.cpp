// ./about/About.cpp : 实现文件
//
#include "checkBox.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include <QToolTip>
#include <QCursor>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QScreen>
#include "labelDeviceBase.hpp"

//鼠标停留多少毫秒后显示提示
static const int TipDelayMs = 2000;

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(CheckBox, LabelUiBase)
END_OSS_MESSAGE_MAP()

CheckBox::CheckBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_checkBox = new QCheckBox(this);

	QObject::connect(m_checkBox, SIGNAL(stateChanged(int)), this, SLOT(OnStateChanged(int)));

	m_tipTimer = new QTimer(this);
	m_tipTimer->setSingleShot(true);
	m_tipTimer->setInterval(TipDelayMs);
	QObject::connect(m_tipTimer, SIGNAL(timeout()), this, SLOT(OnTipTimeout()));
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

	//图标：配置后图标铺满整个控件
	char acBuf[OSS_MAX_PATH];
	OssGetProfileByJson(initJson, "icon", "", acBuf, sizeof(acBuf));
	if (acBuf[0] != '\0' && !m_icon.load(QString::fromUtf8(acBuf)))
	{
		WriteLog("checkBox 图标加载失败:%s\n", acBuf);
	}

	//提示内容
	char acTips[500];
	OssGetProfileByJson(initJson, "tips", "", acTips, sizeof(acTips));
	m_tips = QString::fromUtf8(acTips);

	updateScaledIcon();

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

	updateScaledIcon();
}

/**
 *      绘制图标，图标铺满整个控件
 */
void CheckBox::paintEvent(QPaintEvent* event)
{
	if (m_scaledIcon.isNull())
	{
		return;
	}

	QPainter painter(this);
	painter.drawPixmap(0, 0, m_scaledIcon);
}

void CheckBox::enterEvent(QEnterEvent* event)
{
	LabelUiBase::enterEvent(event);

	if (m_tipTimer != nullptr && !m_tips.isEmpty())
	{
		m_tipTimer->start();
	}
}

void CheckBox::leaveEvent(QEvent* event)
{
	hideTips();

	LabelUiBase::leaveEvent(event);
}

/**
 *      鼠标停留在控件上达到提示延时
 */
void CheckBox::OnTipTimeout()
{
	if (m_tips.isEmpty())
	{
		return;
	}

	//提示框显示在鼠标上右方，上右方显示不下时限制到鼠标左侧
	QPoint cursorPos = QCursor::pos();

	//估算提示框大小
	QFontMetrics fm(QToolTip::font());
	QRect textRect = fm.boundingRect(QRect(0, 0, 360, 360), Qt::TextWordWrap | Qt::AlignLeft, m_tips);
	const int padding = 6;
	const int gap = 10;
	int tipWidth = textRect.width() + padding * 2;
	int tipHeight = textRect.height() + padding * 2;

	QScreen* pScreen = QGuiApplication::screenAt(cursorPos);
	if (pScreen == nullptr)
	{
		pScreen = screen();
	}
	QRect screenRect = (pScreen != nullptr) ? pScreen->availableGeometry() : QRect(cursorPos, QSize(1, 1));

	//默认：提示框左下角位于鼠标右上方
	int posX = cursorPos.x() + gap;
	int posY = cursorPos.y() - tipHeight - gap;

	//上右方超出屏幕，则改到鼠标左侧
	if (posX + tipWidth > screenRect.right() || posY < screenRect.top())
	{
		posX = cursorPos.x() - tipWidth - gap;
		posY = cursorPos.y() - tipHeight - gap;
	}

	//左侧也放不下时贴屏幕边
	if (posX < screenRect.left())
	{
		posX = screenRect.left();
	}
	if (posY < screenRect.top())
	{
		posY = screenRect.top();
	}

	QToolTip::showText(QPoint(posX, posY), m_tips, this);
}

/**
 *      按当前控件大小重新生成显示用的图标
 */
void CheckBox::updateScaledIcon()
{
	if (m_icon.isNull() || width() <= 0 || height() <= 0)
	{
		m_scaledIcon = QPixmap();
		return;
	}

	//铺满整个控件
	m_scaledIcon = m_icon.scaled(width(), height(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

/**
 *      取消提示
 */
void CheckBox::hideTips()
{
	if (m_tipTimer != nullptr)
	{
		m_tipTimer->stop();
	}

	QToolTip::hideText();
}

/**
	 *		选中状态变化后向指定设备发送消息，wparam 为当前选中状态
	 */


void CheckBox::OnStateChanged(int state)
{
	//点击后不再显示提示
	hideTips();

	const char* toDeviceId = m_property["to"].asCString();
	LabelDeviceBase* toDevice = GetDeviceById( toDeviceId);
	if (toDevice == nullptr)
	{
		WriteLog("缺少目标，消息无法转发:%s\n", toDeviceId != nullptr ? toDeviceId : "");
		return;
	}

	//wparam：1 选中，0 未选中
	WParam checked = (WParam)(m_checkBox->isChecked() ? 1 : 0);

	toDevice->SendCommand(m_property["toMsg"].asCString()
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

