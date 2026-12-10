#pragma once
#include "labelUiBase.hpp"
#include <QLabel>
#include <QTableWidget>

class AboutUi : public LabelUiBase
{
	Q_OBJECT

public:
	AboutUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~AboutUi();

	/**
	 *      初始化实例的方法
	 */
	virtual bool DeviceInit(OssJson& initJson) override;

	/**
   *      逆初始化方法
   */
	virtual bool DeviceDeinit() override;

	/**
	*      启动start之后说明驱动设备都已经准备好了
   */
	virtual bool DeviceStart() override;

	/**
	 *      停止主线程
	*/
	virtual bool DeviceStop() override;

signals:
	void AddDriverInfoSignal(OssJson driverInfos);

public slots:
	void OnAddDriverInfo(OssJson driverInfos);
protected:

	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;
	virtual void paintEvent(QPaintEvent* event) override;

private:
	QTableWidget* m_driverInfos;

};


