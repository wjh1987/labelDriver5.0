#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <qlineedit.h>
#include <QLabel>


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

public:
	

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

signals:

public slots:
	/**
	 *		浏览文件
	 */
	void OnScanFile();

private:
	QPushButton* m_scanBtn = nullptr;
	QString		m_title="open file";
	QString		m_filter = "All Files (*)";
	QString		m_defaultDir = "./";
	LabelDeviceBase* m_toDevice = nullptr;
};


