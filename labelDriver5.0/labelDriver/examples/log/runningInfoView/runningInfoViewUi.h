#pragma once

#include "labelUiBase.hpp"

#include <QListWidget>
#include <QString>
#include <QStringList>
#include <QStringListModel>
#include <QTableWidget>

#include <vector>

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
	/**
	 * 按 m_showColumns 重建表头（列数、标题），并应用一次宽度
	 */
	void setupColumns();

	/**
	 * 按 m_infoWidths 的比例把表宽分配到各列
	 */
	void applyColumnWidths();

	QTableWidget* m_tableWidget = nullptr;
	int m_maxLine = 1500;
	std::vector<std::string>	m_showColumns; //实际显示的属性 key（按 cfg showInfo 顺序）       
	std::vector<int> m_infoWidths;      //与 m_showColumns 对齐的宽度比例
	std::vector<int> m_colContentWidth; //与 m_showColumns 对齐的各列内容所需宽度（取历史最大值）
};
