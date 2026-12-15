// ./html/iconButton/iconButton.cpp : 实现文件
//
#include "iconButton.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <string.h>
#include <stdint.h>
#include <QPainter>
#include <QToolTip>
#include <QCursor>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QScreen>
#include "labelDeviceBase.hpp"

//鼠标停留多少毫秒后显示提示
static const int TipDelayMs = 2000;

BEGIN_OSS_MESSAGE_MAP(IconButton, LabelUiBase)
END_OSS_MESSAGE_MAP()

IconButton::IconButton(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	setCursor(Qt::PointingHandCursor);

	m_tipTimer = new QTimer(this);
	m_tipTimer->setSingleShot(true);
	m_tipTimer->setInterval(TipDelayMs);
	QObject::connect(m_tipTimer, SIGNAL(timeout()), this, SLOT(OnTipTimeout()));
}

IconButton::~IconButton()
{
	//不能删除，由Qt父子关系释放
}

/**
 *      初始化实例的方法
 */
bool IconButton::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	char acBuf[OSS_MAX_PATH];

	//图标
	OssGetProfileByJson(initJson, "icon", "", acBuf, sizeof(acBuf));
	m_iconPath = QString::fromUtf8(acBuf);
	if (m_iconPath.isEmpty())
	{
		WriteLog("iconButton 缺少图标配置(icon)\n");
	}
	else if (!m_icon.load(m_iconPath))
	{
		WriteLog("iconButton 图标加载失败:%s\n", acBuf);
	}

	//模式
	OssGetProfileByJson(initJson, "mode", "button", acBuf, sizeof(acBuf));
	m_bCheckMode = (strcmp(acBuf, "checkBox") == 0 || strcmp(acBuf, "checkbox") == 0);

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
bool IconButton::DeviceDeinit()
{
	hideTips();

	return LabelUiBase::DeviceDeinit();
}

/**
 *      开始主线程
 */
bool IconButton::DeviceStart()
{
	if (!LabelUiBase::DeviceStart())
	{
		return false;
	}

	LabelDeviceBase* toDevice = GetDeviceById(m_property["to"].asCString());
	if (toDevice == nullptr)
	{
		WriteLog("toDevice is nullptr:%s\n", m_property["to"].asCString());
	}

	return true;
}

/**
 *      窗口改变尺寸
 */
void IconButton::resizeEvent(QResizeEvent* event)
{
	LabelUiBase::resizeEvent(event);

	updateScaledIcon();
}

/**
 *      绘制图标与选中覆盖膜
 */
void IconButton::paintEvent(QPaintEvent* event)
{
	QPainter painter(this);

	//没有图标时只画一个边框占位，不影响后面的状态绘制
	if (m_scaledIcon.isNull())
	{
		painter.drawRect(rect().adjusted(0, 0, -1, -1));
	}
	else
	{
		painter.drawPixmap((width() - m_scaledIcon.width()) / 2
			, (height() - m_scaledIcon.height()) / 2
			, m_scaledIcon);
	}

	//按下时压暗，给出点击反馈
	if (m_bPressed)
	{
		painter.fillRect(rect(), QColor(0, 0, 0, 60));
	}

	//checkBox 模式下选中时覆盖一层明显的膜，与非选中状态区分
	if (m_bCheckMode && m_bChecked)
	{
		painter.fillRect(rect(), QColor(0, 120, 215, 110));

		QPen pen(QColor(0, 120, 215, 230));
		pen.setWidth(2);
		painter.setPen(pen);
		painter.drawRect(rect().adjusted(1, 1, -2, -2));
	}
}

void IconButton::enterEvent(QEnterEvent* event)
{
	LabelUiBase::enterEvent(event);

	if (m_tipTimer != nullptr && !m_tips.isEmpty())
	{
		m_tipTimer->start();
	}
}

void IconButton::leaveEvent(QEvent* event)
{
	hideTips();

	LabelUiBase::leaveEvent(event);
}

void IconButton::mousePressEvent(QMouseEvent* event)
{
	if (event->button() != Qt::LeftButton)
	{
		LabelUiBase::mousePressEvent(event);
		return;
	}

	//点击后不再显示提示
	hideTips();

	m_bPressed = true;
	update();

	event->accept();
}

void IconButton::mouseReleaseEvent(QMouseEvent* event)
{
	if (event->button() != Qt::LeftButton || !m_bPressed)
	{
		LabelUiBase::mouseReleaseEvent(event);
		return;
	}

	m_bPressed = false;
	update();

	event->accept();

	//在控件外释放不响应
	if (!rect().contains(event->pos()))
	{
		return;
	}

	if (m_bCheckMode)
	{
		m_bChecked = !m_bChecked;
		update();

		//wparam：1 选中，0 未选中
		sendCheckCommand(m_bChecked ? 1 : 0);
	}
	else
	{
		sendButtonCommand();
	}
}

/**
 *      鼠标停留在控件上达到提示延时
 */
void IconButton::OnTipTimeout()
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
 *      button 模式下按 button.ui 的方式发送一次命令
 */
void IconButton::sendButtonCommand()
{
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

/**
 *      checkBox 模式下发送状态命令，checked：1 选中，0 未选中
 */
void IconButton::sendCheckCommand(int checked)
{
	const char* toDeviceId = m_property["to"].asCString();
	LabelDeviceBase* toDevice = GetDeviceById(toDeviceId);
	if (toDevice == nullptr)
	{
		WriteLog("缺少目标，消息无法转发:%s\n", toDeviceId != nullptr ? toDeviceId : "");
		return;
	}

	toDevice->SendCommand(m_property["toMsg"].asCString()
		, (WParam)(intptr_t)checked
		, (LParam)m_property["lparam"].asCString()
	);
}

/**
 *      按当前控件大小重新生成显示用的图标
 */
void IconButton::updateScaledIcon()
{
	if (m_icon.isNull() || width() <= 0 || height() <= 0)
	{
		m_scaledIcon = QPixmap();
		return;
	}

	m_scaledIcon = m_icon.scaled(width(), height(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

/**
 *      取消提示
 */
void IconButton::hideTips()
{
	if (m_tipTimer != nullptr)
	{
		m_tipTimer->stop();
	}

	QToolTip::hideText();
}

static OssVersion g_version={
	"V5.0.0.0",
	"iconButton",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create iconButton ui driver 2026.12.14\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(IconButton)
