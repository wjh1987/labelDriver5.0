// ./about/About.cpp : 实现文件
//
#include "button.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include <QFileDialog>
#include <QToolTip>
#include <QCursor>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QScreen>
#include "labelDeviceBase.hpp"

//鼠标停留多少毫秒后显示提示
static const int TipDelayMs = 2000;

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(Button, LabelUiBase)
END_OSS_MESSAGE_MAP()

Button::Button(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_button = new QPushButton(this);

	QObject::connect(m_button, SIGNAL(clicked()), this, SLOT(OnClicked()));

	m_tipTimer = new QTimer(this);
	m_tipTimer->setSingleShot(true);
	m_tipTimer->setInterval(TipDelayMs);
	QObject::connect(m_tipTimer, SIGNAL(timeout()), this, SLOT(OnTipTimeout()));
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

	//图标：配置后图标铺满整个控件，按钮背景透明以便露出图标
	char acBuf[OSS_MAX_PATH];
	OssGetProfileByJson(initJson, "icon", "", acBuf, sizeof(acBuf));
	if (acBuf[0] != '\0' && !m_icon.load(QString::fromUtf8(acBuf)))
	{
		WriteLog("button 图标加载失败:%s\n", acBuf);
	}
	if (!m_icon.isNull())
	{
		m_button->setFlat(true);
		m_button->setStyleSheet("background: transparent; border: none;");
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

	updateScaledIcon();
}

/**
 *      绘制图标，图标铺满整个控件
 */
void Button::paintEvent(QPaintEvent* event)
{
	if (m_scaledIcon.isNull())
	{
		return;
	}

	QPainter painter(this);
	painter.drawPixmap(0, 0, m_scaledIcon);
}

void Button::enterEvent(QEnterEvent* event)
{
	LabelUiBase::enterEvent(event);

	if (m_tipTimer != nullptr && !m_tips.isEmpty())
	{
		m_tipTimer->start();
	}
}

void Button::leaveEvent(QEvent* event)
{
	hideTips();

	LabelUiBase::leaveEvent(event);
}

/**
 *      鼠标停留在控件上达到提示延时
 */
void Button::OnTipTimeout()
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
void Button::updateScaledIcon()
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
void Button::hideTips()
{
	if (m_tipTimer != nullptr)
	{
		m_tipTimer->stop();
	}

	QToolTip::hideText();
}

/**
	 *		浏览文件
	 */


void Button::OnClicked()
{
	//点击后不再显示提示
	hideTips();

	const char* toDeviceId = m_property["to"].asCString();
	LabelDeviceBase* toDevice = GetDeviceById(toDeviceId);
	if (toDevice == nullptr)
	{
		WriteLog("缺少目标，消息无法转发:%s\n", toDeviceId != nullptr ? toDeviceId : "");
		return;
	}

	OssJson lParam(m_property["lparam"].asCString());
	toDevice->SendCommand(m_property["toMsg"].asCString()
		, (WParam)m_property["wparam"].asCString()
		, (LParam)&lParam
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

