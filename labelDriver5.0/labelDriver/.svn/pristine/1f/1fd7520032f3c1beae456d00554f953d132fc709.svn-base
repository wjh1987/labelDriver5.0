// ./about/About.cpp : 实现文件
//
#include "ImgUi.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include "labelDeviceBase.hpp"
#include <QPainter>

//decodeImgFile
BEGIN_OSS_MESSAGE_MAP(ImgUi, LabelUiBase)
	OSS_REQUEST_COMMAND("decodeImgFile", ImgUi::OnDecodeImage)
	OSS_REQUEST_COMMAND("showImage", ImgUi::OnShowImage)
END_OSS_MESSAGE_MAP()

ImgUi::ImgUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
    :LabelUiBase(pParentDdfwUi, pParentDevice)
	, m_threadMutex()
{
	qRegisterMetaType<QPixmap>("QPixmap");
	connect(this, SIGNAL(updateCurrentImage(QPixmap)), this, SLOT(OnUpdateCurrentImage(QPixmap)), Qt::ConnectionType::QueuedConnection);

	//设置监听鼠标消息
	setMouseTracking(true);
}

ImgUi::~ImgUi()
{
}

/**
	 *      初始化实例的方法
	 */
bool ImgUi::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}
	
	strncpy(m_currentImgPath, initJson["src"].asCString(), sizeof(m_currentImgPath));

	std::string decoders = initJson["decoder"].asCString();
	decoders += ",";

	char* pcDecoders = OssSkipToD(decoders.c_str());
	char* pcCurrentEnd = strstr(pcDecoders, ",");

	while (pcCurrentEnd)
	{
		*pcCurrentEnd = '\0';
		LabelDeviceBase* decoder = GetDeviceById(pcDecoders);
		if (decoder)
		{
			m_decoders.push_back(decoder);
		}

		pcDecoders = OssSkipToD(pcCurrentEnd+1);
		pcCurrentEnd = strstr(pcDecoders, ",");
	}

	return true;
}

/**
*      逆初始化方法
*/
bool ImgUi::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
	*      开始主线程
   */
bool ImgUi::DeviceStart()
{
	m_explorerDevice = GetDeviceById(m_property["explorerId"].asCString());
	if (m_explorerDevice == nullptr)
	{
		WriteLog("missing explorer device unable to flip page;%s\n", m_property["explorerId"].asCString());//Missing browser control unable to flip pages
	}

	showImage();
	
	return LabelUiBase::DeviceStart();
}

/**
 *      停止主线程
*/
bool ImgUi::DeviceStop()
{
	m_bRunning = false;
	m_threadMutex.Lock();
	m_threadMutex.Unlock();
	if (m_hThread)
	{
		OssFreeThread(m_hThread);
		m_hThread = nullptr;
	}

	return LabelUiBase::DeviceStop();
}

/**
	 *		加载图片线程
	 */
DWord ImgUi::LoadImgThread(void* pContext)
{
	ImgUi* pThis = (ImgUi*)pContext;
	pThis->LoadImageMain();
	return 0;
}
void ImgUi::LoadImageMain()
{
	OssAutoMutex autoMutex(m_threadMutex);

	//解码当前图片
	OssJson request;
	OssJson response;
	request["msg"]["src"] = m_currentImgPath;

	for (int i = 0; i < m_decoders.size(); i++)
	{
		m_decoders[i]->SendRequestCommand("decodeImg", request, response);
		if (response["result"] == "success")
		{
			OssJson& msg = response["msg"];
			OssJson& data = msg["data"];
			OssJson& width = msg["width"];
			OssJson& height = msg["height"];

			m_imgData = data.asVectorByte();
			m_srcSize.setWidth(width.asInt());
			m_srcSize.setHeight(height.asInt());

			initDispRect();

			QImage img(data.asBytes(), width.asInt(), height.asInt(), QImage::Format_RGBA8888);
			QPixmap pixmap = QPixmap::fromImage(img);

			emit updateCurrentImage(pixmap);
			break;
		}
	}
}

/**
	 *		初始化显示位置
	 */
bool ImgUi::initDispRect()
{
	//扩大到整幅画面，并保留比例
	int iDispWidth = width();
	int iDispHeight = 1.0 * iDispWidth * m_srcSize.height() / m_srcSize.width();

	if (iDispHeight > height())
	{
		iDispHeight = height();
		iDispWidth = 1.0* iDispHeight * m_srcSize.width() / m_srcSize.height();
	}

	int x = (width() - m_srcSize.width()) / 2;
	int y = (height() - m_srcSize.height()) / 2;

	m_srcRect.setRect(x , y, m_srcSize.width(), m_srcSize.height());

	//保持当前的显示比例
	m_dispRatio = 1.0*iDispWidth / m_srcSize.width();//这有错误

	return true;
}


/**
	 *		根据当前窗口位置和显示比例获取数据源的区域和目标区域
	 */
bool ImgUi::getDispRectInfo(QRect& srcRect, QRect& dispRect)
{
	int iWidth = m_srcRect.width() * m_dispRatio;
	int iHeight = m_srcRect.height() * m_dispRatio;
	int left = m_srcRect.x() - (iWidth - m_srcRect.width()) / 2;
	int top = m_srcRect.y() - (iHeight - m_srcRect.height()) / 2;
	int right = left + iWidth;
	int	bottom = top + iHeight;

	int srcLeft = 0;
	int srcTop = 0;
	int srcRight = m_srcRect.width();
	int srcBottom = m_srcRect.height();

	if (left < 0)
	{
		srcLeft -= (left - 0) / m_dispRatio;
		left = 0;
	}
	if (top < 0)
	{
		srcTop -= (top - 0) / m_dispRatio;
		top = 0;
	}

	if (right > width())
	{
		srcRight -= (right - width()) / m_dispRatio;
		right = width();
	}
	if (bottom > height())
	{
		srcBottom -= (bottom - height()) / m_dispRatio;
		bottom = height();
	}

	srcRect.setRect(srcLeft, srcTop, srcRight - srcLeft, srcBottom - srcTop);
	dispRect.setRect(left, top, right - left, bottom - top);

	return true;
}


void ImgUi::OnUpdateCurrentImage(QPixmap img)
{
	m_currentImg = img;// QPixmap::fromImage(img);//消息发送不能用QImage

	repaint();
}


void ImgUi::resizeEvent(QResizeEvent* event)
{
	int btnWidth = width() / 30;
	int btnHeight = height() / 5;

	if (btnWidth < 10)
	{
		btnWidth = 10;
	}
	if (btnWidth > 50)
	{
		btnWidth = 50;
	}
	if (btnHeight < 10)
	{
		btnHeight = 10;
	}

	m_leftBtnRect.setRect(0, (height() - btnHeight) / 2, btnWidth, btnHeight);
	m_rightBtnRect.setRect(width() - btnWidth, (height() - btnHeight) / 2, btnWidth, btnHeight);

	initDispRect();
	update();
}

/**
	 *		绘制当前图片
	 */
void ImgUi::paintEvent(QPaintEvent* event)
{
	LabelUiBase::paintEvent(event);

	QPainter painter(this);
	if (m_currentImg.isNull())
	{
		char acText[300];
		snprintf(acText, sizeof(acText), "no image to show:%s", m_currentImgPath);
		painter.drawText(0, 0, width(), height(), Qt::AlignHCenter|Qt::AlignVCenter, acText);
		return;
	}

	QRect source;
	QRect target;

	getDispRectInfo(source, target);

	painter.drawPixmap(target, m_currentImg, source);
	int iFontSize = m_rightBtnRect.height() / 2.5;
	if (m_rightBtnRect.width() < m_rightBtnRect.height())
	{
		iFontSize = m_rightBtnRect.width() / 2.5;
	}

	painter.setFont(QFont("宋体", iFontSize));
	if (m_btnState == IMG_BTN_STATE_SHOW_RIGHT)
	{
		painter.fillRect(m_rightBtnRect, QColor(44,44,44));
		painter.drawText(m_rightBtnRect, "下一页", Qt::AlignHCenter | Qt::AlignVCenter);
	}
	
	if (m_btnState == IMG_BTN_STATE_SHOW_LEFT)
	{
		painter.fillRect(m_leftBtnRect, QColor(44, 44, 44));
		painter.drawText(m_leftBtnRect, "上一页", Qt::AlignHCenter | Qt::AlignVCenter);
	}

	painter.drawRect(1, 1, width() - 2, height() - 2);

	if(OssGetTickCount() - m_lastShowRatioTime < 500)
	{
		char acRatio[30];
		OssSnprintf(acRatio, sizeof(acRatio), "%.2f%%", m_dispRatio*100);

		int iDispWidth = width() / 15;
		int iDispHeight = height() / 15;
		iFontSize = iDispHeight / 3;
		if (iDispWidth < iDispHeight)
		{
			iFontSize = iDispWidth / 3;
		}

		painter.setFont(QFont("宋体", iFontSize));
		QRect ratioRect((width() - iDispWidth) / 2, (height() - iDispHeight) / 2, iDispWidth, iDispHeight);
		painter.fillRect(ratioRect, QColor(44, 44, 44));
		painter.drawText(ratioRect, acRatio, Qt::AlignHCenter | Qt::AlignVCenter);

		update();
	}
}

void ImgUi::mouseMoveEvent(QMouseEvent* ev)
{
	if (m_btnState == IMG_BTN_STATE_MOVING)
	{
		int x = ev->x() + m_startMovePos.x();
		int y = ev->y() + m_startMovePos.y();
		m_srcRect.setRect(x, y, m_srcRect.width(), m_srcRect.height());

		update();
		return;
	}


	if (m_explorerDevice == nullptr)
	{
		return;
	}

	int posX = ev->x();
	int posY = ev->y();

	ImgBtnState state = IMG_BTN_STATE_NONE;
	if (m_leftBtnRect.contains(posX, posY))
	{
		state = IMG_BTN_STATE_SHOW_LEFT;
	}
	else if (m_rightBtnRect.contains(posX, posY))
	{
		state = IMG_BTN_STATE_SHOW_RIGHT;
	}
	else
	{
		state = IMG_BTN_STATE_NONE;
	}

	if (state != m_btnState)
	{
		m_btnState = state;
		update();
	}
}

void ImgUi::mousePressEvent(QMouseEvent* event)
{
	if (m_leftBtnRect.contains(event->pos()) || m_rightBtnRect.contains(event->pos()))
	{
		return;
	}
	
	m_startMovePos.setX(m_srcRect.left() - event->x());
	m_startMovePos.setY(m_srcRect.top() - event->y());
	m_btnState = IMG_BTN_STATE_MOVING;
}

void ImgUi::mouseReleaseEvent(QMouseEvent* event)
{
	if (m_btnState == IMG_BTN_STATE_MOVING)
	{
		m_btnState = IMG_BTN_STATE_NONE;
		return;
	}

	if (m_explorerDevice == nullptr)
	{
		return;
	}

	if (m_leftBtnRect.contains(event->pos()))
	{
		m_explorerDevice->SendCommand("prePage", nullptr, nullptr);
	}
	else if (m_rightBtnRect.contains(event->pos()))
	{
		m_explorerDevice->SendCommand("nextPage", nullptr, nullptr);
	}

	m_btnState = IMG_BTN_STATE_NONE;
}

void ImgUi::wheelEvent(QWheelEvent* event)
{
	//Returns the relative amount that the wheel was rotated, in eighths of a degree. 
	//WriteLog("ImgUi::wheelEvent %d\n", event->angleDelta().y());
	double delta = event->angleDelta().y() / 8;
	if (delta > 0) {                    // 当滚轮远离使用者时
		delta = delta / 80;
		if (delta < 0.01)
		{
			delta = 0.01;
		}
		m_dispRatio += delta;

		if (m_dispRatio > 16.0)
		{
			m_dispRatio = 16.0;
		}
	}
	else {                                     // 当滚轮向使用者方向旋转时
		delta = -delta / 100;
		if (delta < 0.01)
		{
			delta = 0.01;
		}
		m_dispRatio -= delta;

		if (m_dispRatio < 0.10)
		{
			m_dispRatio = 0.10;
		}
	}

	m_lastShowRatioTime = OssGetTickCount();
	update();
}

/**
	 *		解码指定的文件
	 */
int ImgUi::OnDecodeImage(const OssJson& request, OssJson& response)
{
	//通过本身的解码器解码
	//request["msg"]["src"] = m_currentImgPath;

	for (int i = 0; i < m_decoders.size(); i++)
	{
		m_decoders[i]->SendRequestCommand("decodeImg", request, response);
		if (response["result"] == "success")
		{
			return MSG_OK;
		}
	}

	return MSG_EXECUTE_ERROR;
}

/**
 *		显示指定文件
 */
int ImgUi::OnShowImage(const OssJson& request, OssJson& response)
{
	strncpy(m_currentImgPath, request["msg"]["src"].asCString(), sizeof(m_currentImgPath));
	showImage();
	return MSG_OK;
}

void ImgUi::showImage()
{
	m_bRunning = false;
	m_threadMutex.Lock();
	m_threadMutex.Unlock();
	if (m_hThread)
	{
		OssFreeThread(m_hThread);
		m_hThread = nullptr;
	}

	m_bRunning = true;
	m_hThread = OssCreateThread(ImgUi::LoadImgThread, this);
}

static OssVersion g_version={
	"V5.0.0.0",
	"ImgUi",
	"wjh",
	__DATE__" " __TIME__,
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create img ui driver wmissing 2023.08.18\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(ImgUi)

