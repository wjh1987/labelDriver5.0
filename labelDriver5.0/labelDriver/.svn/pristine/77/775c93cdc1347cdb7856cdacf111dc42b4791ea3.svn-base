#pragma once
#include "labelUiBase.hpp"
#include <QListWidget>
#include <QStringListModel>
#include <QTableWidget>

#//undef _USRDLL
class  DLL_API LogMasterUi : public  LabelUiBase
{
	Q_OBJECT

public:
	LogMasterUi(QWidget* pParentDdfwUi,LabelDeviceBase *pParentDevice);
	virtual ~LogMasterUi();

protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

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

	/**
	 *		接收日志信息
	 */
	ReportManageHandleType OnRecvLogInfo(LdDataType tDataType, OssJson& requestData);
public:

signals:
	void LogSignal(OssJson logInfo);

public slots:
	void OnLog(OssJson logInfo);

private:
	QTableWidget*		m_logTableWidget;
	int					m_maxLine = 1500;
public:
	
};


