#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <qlineedit.h>
#include <QLabel>
#include <QTimer>
#include <QPixmap>


//division
class FileScan : public LabelUiBase
{
	Q_OBJECT

public:
	FileScan(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~FileScan();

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

protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

	/**
	 *      绘制图标，图标按比例缩放后靠左显示
	 */
	virtual void paintEvent(QPaintEvent* event) override;

	/**
	 *      鼠标进入/离开，控制提示的显示
	 */
	virtual void enterEvent(QEnterEvent* event) override;
	virtual void leaveEvent(QEvent* event) override;

public:
	

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

signals:

public slots:
	/**
	 *		浏览文件
	 */
	void OnScanFile();

	/**
	 *		鼠标停留达到提示延时，显示提示
	 */
	void OnTipTimeout();

private:
	/**
	 *		按当前控件大小重新生成显示用的图标
	 */
	void updateScaledIcon();

	/**
	 *		取消提示
	 */
	void hideTips();

private:
	QPushButton* m_scanBtn = nullptr;
	QString		m_title="open file";
	QString		m_filter = "All Files (*)";
	QString		m_defaultDir = "./";
	LabelDeviceBase* m_toDevice = nullptr;
	QPixmap		m_icon;						//原始图标
	QPixmap		m_scaledIcon;				//按控件大小缩放后的图标
	int			m_iconPad = 0;				//图标占用的左侧宽度（含间距），用于按钮文字让位
	QString		m_fullText;					//按钮完整文字，缩放时按可用宽度做省略
	QString		m_tips;						//提示内容
	QTimer*		m_tipTimer = nullptr;		//提示延时定时器
};


