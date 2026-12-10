#pragma once

#include "labelUiBase.hpp"

#include <QListWidget>
#include <QStringListModel>
#include <QTableWidget>

class DLL_API RunningInfoMasterUi : public LabelUiBase
{
	Q_OBJECT
public:
	RunningInfoMasterUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~RunningInfoMasterUi();

protected:
	virtual void resizeEvent(QResizeEvent* event) override;

	virtual bool DeviceInit(OssJson& initJson) override;
	virtual bool DeviceDeinit() override;
	virtual bool DeviceStart() override;
	virtual bool DeviceStop() override;

	ReportManageHandleType OnRecvRunningInfo(LdDataType tDataType, OssJson& requestData);

signals:
	void RunningInfoSignal(OssJson runningInfo);

public slots:
	void OnRunningInfo(OssJson runningInfo);

private:
	QTableWidget* m_tableWidget = nullptr;
	int m_maxLine = 1500;
};
