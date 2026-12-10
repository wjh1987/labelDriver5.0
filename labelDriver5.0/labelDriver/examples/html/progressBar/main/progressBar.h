#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <QProgressBar.h>
#include <QLabel>


//division
class ProgressBar : public LabelUiBase
{
	Q_OBJECT
public:
	ProgressBar(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~ProgressBar();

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

signals:
	void ProgressSignal(OssJson progressInfo);
public slots:
	void OnProgress(OssJson progressInfo);
public:
	

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP();

private:
	ReportManageHandleType OnProgressInfoReport(LdDataType tDataType, OssJson& jsonReportData);

private:
	QProgressBar* m_bar = nullptr;
};


