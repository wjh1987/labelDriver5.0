#pragma once
#include "labelUiBase.hpp"
#include <QImage>
#include <QPixmap>
#include <QMouseEvent>
#include <QWheelEvent>

enum ImgBtnState
{
	IMG_BTN_STATE_NONE,
	IMG_BTN_STATE_SHOW_LEFT,
	IMG_BTN_STATE_SHOW_RIGHT,
	IMG_BTN_STATE_MOVING,
};

class ImgUi : public LabelUiBase
{
	Q_OBJECT

public:
	ImgUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~ImgUi();

	/**
	 *      初始化实例的方法
	 */
	virtual bool DeviceInit(OssJson& initJson) override;

	/**
   *      逆初始化方法
   */
	virtual bool DeviceDeinit() override;

	/**
	*      开始主线程
   */
	virtual bool DeviceStart() override;

	/**
	 *      停止主线程
	*/
	virtual bool DeviceStop() override;

signals:
	void updateCurrentImage(QPixmap img);

public slots:
	void OnUpdateCurrentImage(QPixmap img);

protected:

	/**
	 *		加载图片线程
	 */
	static DWord LoadImgThread(void* pContext);
	void LoadImageMain();

	/**
	 *		解码指定的文件
	 */
	int OnDecodeImage(const OssJson& request,OssJson& response);

	/**
	 *		显示指定文件
	 */
	int OnShowImage(const OssJson& request, OssJson& response);
	void showImage();

	/**
	 *		初始化显示位置
	 */
	bool initDispRect();

	/**
	 *		根据当前窗口位置和显示比例获取数据源的区域和目标区域
	 */
	bool getDispRectInfo(QRect& srcRect,QRect& dispRect);

	virtual void resizeEvent(QResizeEvent* event) override;
	virtual void paintEvent(QPaintEvent* event) override;
	virtual void mouseMoveEvent(QMouseEvent* event) override;
	virtual void mousePressEvent(QMouseEvent* event) override;
	virtual void mouseReleaseEvent(QMouseEvent* event) override;
	virtual void wheelEvent(QWheelEvent* event) override;

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

private:
	QPixmap		m_currentImg;
	char		m_currentImgPath[OSS_MAX_PATH];
	LabelDeviceBase* m_explorerDevice = nullptr;

	ImgBtnState			m_btnState = IMG_BTN_STATE_NONE;
	QRect				m_leftBtnRect;
	QRect				m_rightBtnRect;
	std::vector<Byte>	m_imgData;
	QSize				m_srcSize;		//原始图片的大小
	QRect				m_srcRect;		//当前原数据的位置
	double				m_dispRatio=1.0;	//当前显示比例
	DWord				m_lastShowRatioTime = 0;
	QPoint				m_startMovePos;

	std::vector<LabelDeviceBase*>	m_decoders;
	OssMutex						m_threadMutex;
	bool							m_bRunning = false;
	Handle							m_hThread = nullptr;
};


