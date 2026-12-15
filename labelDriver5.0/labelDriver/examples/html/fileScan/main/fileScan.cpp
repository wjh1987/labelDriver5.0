// ./about/About.cpp : 实现文件
//
#include "fileScan.h"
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
BEGIN_OSS_MESSAGE_MAP(FileScan, LabelUiBase)
END_OSS_MESSAGE_MAP()

FileScan::FileScan(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_scanBtn = new QPushButton(this);

	QObject::connect(m_scanBtn, SIGNAL(clicked()), this, SLOT(OnScanFile()));

	m_tipTimer = new QTimer(this);
	m_tipTimer->setSingleShot(true);
	m_tipTimer->setInterval(TipDelayMs);
	QObject::connect(m_tipTimer, SIGNAL(timeout()), this, SLOT(OnTipTimeout()));
}

FileScan::~FileScan()
{
	//不能删除
	//m_scanBtn
}


/**
	 *      初始化实例的方法
	 */
bool FileScan::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	char acText[100];
	OssGetProfileByJson(initJson, "text", "", acText, sizeof(acText));
	m_scanBtn->setText(acText);
	m_fullText = QString::fromUtf8(acText);

	OssGetProfileByJson(initJson, "title", "打开文件", acText, sizeof(acText));
	m_title = acText;

	OssGetProfileByJson(initJson, "defaultDir", "./", acText, sizeof(acText));
	m_defaultDir = acText;

	OssGetProfileByJson(initJson, "filter", "All Files (*)", acText, sizeof(acText));
	m_filter = acText;

	//图标：配置后图标铺满整个控件，按钮背景透明以便露出图标
	char acBuf[OSS_MAX_PATH];
	OssGetProfileByJson(initJson, "icon", "", acBuf, sizeof(acBuf));
	if (acBuf[0] != '\0' && !m_icon.load(QString::fromUtf8(acBuf)))
	{
		WriteLog("fileScan 图标加载失败:%s\n", acBuf);
	}
	if (!m_icon.isNull())
	{
		m_scanBtn->setFlat(true);
		m_scanBtn->setStyleSheet("background: transparent; border: none;");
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
bool FileScan::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	 *      开始主线程
	*/
bool FileScan::DeviceStart()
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
bool FileScan::DeviceStop()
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
void FileScan::resizeEvent(QResizeEvent* event)
{
	int cx = width();
	int cy = height();
	
	if (m_scanBtn)
	{
		m_scanBtn->move(0, 0);
		m_scanBtn->resize(cx, cy);
	}

	updateScaledIcon();
}

/**
 *      绘制图标，图标按比例缩放后靠左显示
 */
void FileScan::paintEvent(QPaintEvent* event)
{
	if (m_scaledIcon.isNull())
	{
		return;
	}

	QPainter painter(this);
	//图标水平、垂直都居中；右侧文字区域由按钮的 padding-left 让出
	painter.drawPixmap((width() - m_scaledIcon.width()) / 2,
		(height() - m_scaledIcon.height()) / 2, m_scaledIcon);
}

void FileScan::enterEvent(QEnterEvent* event)
{
	LabelUiBase::enterEvent(event);

	if (m_tipTimer != nullptr && !m_tips.isEmpty())
	{
		m_tipTimer->start();
	}
}

void FileScan::leaveEvent(QEvent* event)
{
	hideTips();

	LabelUiBase::leaveEvent(event);
}

/**
 *      鼠标停留在控件上达到提示延时
 */
void FileScan::OnTipTimeout()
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
void FileScan::updateScaledIcon()
{
	if (m_icon.isNull() || width() <= 0 || height() <= 0)
	{
		m_scaledIcon = QPixmap();
		return;
	}

	//按控件高度取方形图标并保持宽高比（避免被横向拉伸），不设上限
	int size = height() - 10;
	if (size < 8)
	{
		size = 8;
	}
	m_scaledIcon = m_icon.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation);

	//图标水平+垂直居中；padding-left 让文字从居中图标右侧开始，在右侧剩余区域内居中
	//padding-right 置 0，把右侧空间全部留给文字，避免窄列下文字两端被裁剪
	const int gap = 6;
	int pad = (width() + m_scaledIcon.width()) / 2 + gap;
	if (pad > width() - 4)
	{
		pad = width() - 4;
	}
	if (pad < 0)
	{
		pad = 0;
	}
	if (pad != m_iconPad)
	{
		m_iconPad = pad;
		m_scanBtn->setStyleSheet(QString("background: transparent; border: none; padding-left: %1px; padding-right: 0px;").arg(pad));
	}

	//按右侧剩余区域的可用宽度省略文字，避免窄列下文字被硬裁剪（ElideRight 始终保留首字）
	const int avail = width() - pad - 4;
	QFontMetrics fm(m_scanBtn->font());
	QString elided = (avail > 0) ? fm.elidedText(m_fullText, Qt::ElideRight, avail) : QString();
	if (elided != m_scanBtn->text())
	{
		m_scanBtn->setText(elided);
	}
}

/**
 *      取消提示
 */
void FileScan::hideTips()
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


void FileScan::OnScanFile()
{
	//点击后不再显示提示
	hideTips();

	QString fileName = QFileDialog::getOpenFileName(this, m_title,
		m_defaultDir,
		m_filter);
	if (fileName.isEmpty()) 
	{
		WriteLog("没有选择文件\n");
		return;
	}

	const char* toDeviceId = m_property["to"].asCString();
	LabelDeviceBase* toDevice = GetDeviceById( toDeviceId);
	if (toDevice == nullptr)
	{
		WriteLog("缺少目标，消息无法转发:%s\n", fileName.toStdString().c_str());
		return;
	}

	OssJson lparam(m_property["lparam"].asCString());
	toDevice->SendCommand(m_property["toMsg"].asCString(), (WParam)fileName.toStdString().c_str(), (LParam)&lparam);
}

static OssVersion g_version={
	"V5.0.0.0",
	"fileScan",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create fileScan ui driver wmissing 2024.11.13\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(FileScan)

