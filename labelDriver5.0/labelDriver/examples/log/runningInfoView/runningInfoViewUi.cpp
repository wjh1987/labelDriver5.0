#include "runningInfoViewUi.h"

#include <QDateTime>
#include <QFileInfo>
#include <QFontMetrics>
#include <QHeaderView>
#include <QMessageBox>
#include <QTableWidgetItem>

#include <ossTime.h>

#include "labelUiDef.hpp"

namespace
{
	//runningInfo 可显示的属性：cfg 的 showInfo 数组里用 key 指定；
	//未指定或为空时全部显示（按此处声明顺序）。defaultWeight 为未指定 infoWidth 时的默认宽度比例。
	struct InfoProp
	{
		const char* key;
		const char* title;
		int defaultWeight;
	};
	const InfoProp kInfoProps[] = {
		{ "dateTime", "时间",     1 },
		{ "deviceId", "设备",     1 },
		{ "info",     "运行信息", 4 },
	};
	const int kInfoPropCount = sizeof(kInfoProps) / sizeof(kInfoProps[0]);

	const char* findPropIndex(const std::string& key)
	{
		for (int i = 0; i < kInfoPropCount; ++i)
		{
			if (OssStricmp(kInfoProps[i].key, key.c_str()) == 0)
			{
				return kInfoProps[i].title;
			}
		}
		return key.c_str();
	}

	//从 runningInfo 中按属性 key 取显示文本（missing 字段 asCString 返回空串，安全）
	const char* infoValue(OssJson& runningInfo, const std::string& key)
	{
		if (key == QLatin1String("deviceId"))
		{
			return runningInfo["deviceId"].asCString();
		}

		const char* data = runningInfo["msg"][key.c_str()].asCString();
		if (data)
		{
			return data;
		}
		return "";
	}
}

RunningInfoMasterUi::RunningInfoMasterUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
	: LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_tableWidget = new QTableWidget(0, 0, this);
	m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
	m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
	m_tableWidget->verticalHeader()->setVisible(false);
	m_tableWidget->horizontalHeader()->setStretchLastSection(false);
	//长文本（运行信息）列允许超出视口，按需出现横向滚动条；按像素滚动更平滑
	m_tableWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	m_tableWidget->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);

	qRegisterMetaType<OssJson>("OssJson");
	bool bRet = connect(this, &RunningInfoMasterUi::RunningInfoSignal,
		this, &RunningInfoMasterUi::OnRunningInfo, Qt::QueuedConnection);
}

RunningInfoMasterUi::~RunningInfoMasterUi()
{
	if (m_tableWidget != nullptr)
	{
		delete m_tableWidget;
		m_tableWidget = nullptr;
	}
}

void RunningInfoMasterUi::resizeEvent(QResizeEvent* event)
{
	if (m_tableWidget != nullptr)
	{
		m_tableWidget->move(0, 0);
		m_tableWidget->resize(width(), height());
		applyColumnWidths();
	}
	LabelUiBase::resizeEvent(event);
}

bool RunningInfoMasterUi::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	if (initJson["maxLine"].ValueType() == JSON_INT_VAL)
	{
		m_maxLine = initJson["maxLine"].asInt();
		if (m_maxLine < 10)
		{
			m_maxLine = 10;
		}
	}

	int upperLevel = initJson["upperLevel"].asInt();
	if (upperLevel < 1)
	{
		upperLevel = 1;
	}
	// 默认注册到上一级（upperLevel=1，接口缺省值）
	RegistListenData(LD_RUNNING_INFO, (DeviceReportFun)&RunningInfoMasterUi::OnRecvRunningInfo, upperLevel);

	//showInfo：声明需要显示的属性（按出现顺序排列）；未指定或为空时显示全部属性。
	//cfg 解析器可能已把属性值解析为数组，也可能保留为字符串，这里两种形态都兼容。
	m_showColumns.clear();
	{
		OssJson* showArr = nullptr;
		OssJson& rawShow = initJson["showInfo"];
		if (rawShow.ValueType() == JSON_ARRAY_VAL)
		{
			for (int i = 0; i < rawShow.Size(); i++)
			{
				m_showColumns.push_back(rawShow[i].asCString());
			}
		}
		else if (rawShow.ValueType() == JSON_STRING_VAL)
		{
			QString s = QString::fromUtf8(rawShow.asCString()).trimmed();
			rawShow.ParseJson(s.toUtf8().constData());
			if (rawShow.ValueType() == JSON_ARRAY_VAL)
			{
				for (int i = 0; i < rawShow.Size(); i++)
				{
					m_showColumns.push_back(rawShow[i].asCString());
				}
			}
		}

		if (m_showColumns.size() == 0)
		{
			m_showColumns.push_back("dateTime");
			m_showColumns.push_back("deviceId");
			m_showColumns.push_back("info");
		}
	}

	//infoWidth：与 m_showColumns 对齐的宽度比例；未指定或长度不足时取各属性默认权重
	m_infoWidths.clear();
	{
		OssJson& rawWidth = initJson["infoWidth"];
		if (rawWidth.ValueType() == JSON_ARRAY_VAL)
		{
			for (size_t i = 0; i < rawWidth.Size(); i++)
			{
				m_infoWidths.push_back(rawWidth[i].asInt());
			}
		}
		else if (rawWidth.ValueType() == JSON_STRING_VAL)
		{
			QString s = QString::fromUtf8(rawWidth.asCString()).trimmed();
			rawWidth.ParseJson(s.toUtf8().constData());

			for (size_t i = 0; i < rawWidth.Size(); i++)
			{
				m_infoWidths.push_back(rawWidth[i].asInt());
			}
		}

		if (m_infoWidths.size() == 0)
		{
			m_infoWidths.push_back(1);
			m_infoWidths.push_back(1);
			m_infoWidths.push_back(4);
		}
		else if (m_infoWidths.size() < m_showColumns.size())
		{
			for (size_t i = 0; i < m_showColumns.size(); i++)
			{
				m_infoWidths.push_back(m_infoWidths[0]);
			}
		}
	}

	setupColumns();

	return true;
}

bool RunningInfoMasterUi::DeviceDeinit()
{
	RevokeListenData(LD_RUNNING_INFO, (DeviceReportFun)&RunningInfoMasterUi::OnRecvRunningInfo);
	return LabelUiBase::DeviceDeinit();
}

bool RunningInfoMasterUi::DeviceStart()
{
	return LabelUiBase::DeviceStart();
}

bool RunningInfoMasterUi::DeviceStop()
{
	return LabelUiBase::DeviceStop();
}

void RunningInfoMasterUi::setupColumns()
{
	if (m_tableWidget == nullptr)
	{
		return;
	}

	const int n = m_showColumns.size();
	m_tableWidget->setRowCount(0);
	m_tableWidget->clear();
	m_tableWidget->setColumnCount(n);
	m_colContentWidth.assign(n, 0);   //列重建，各列内容宽度缓存失效

	QStringList headers;
	for (int i = 0; i < n; ++i)
	{
		headers << findPropIndex(m_showColumns[i]);
	}
	m_tableWidget->setHorizontalHeaderLabels(headers);

	applyColumnWidths();
}

void RunningInfoMasterUi::applyColumnWidths()
{
	if (m_tableWidget == nullptr)
	{
		return;
	}
	const int n = m_tableWidget->columnCount();
	if (n <= 0 || m_infoWidths.size() != static_cast<size_t>(n))
	{
		return;
	}

	QHeaderView* header = m_tableWidget->horizontalHeader();
	header->setStretchLastSection(false);
	for (int i = 0; i < n; ++i)
	{
		header->setSectionResizeMode(i, QHeaderView::Interactive);
	}

	const int total = m_tableWidget->viewport()->width();
	int sum = 0;
	for (int i = 0; i < n; ++i)
	{
		sum += m_infoWidths[i];
	}
	if (sum <= 0)
	{
		sum = 1;
	}

	//前 n-1 列按比例分配，最后一列吸收余数，确保总宽恰好填满
	int used = 0;
	for (int i = 0; i < n - 1; ++i)
	{
		int w = total * m_infoWidths[i] / sum;
		if (w < 1)
		{
			w = 1;
		}
		m_tableWidget->setColumnWidth(i, w);
		used += w;
	}
	int last = total - used;
	if (last < 1)
	{
		last = 1;
	}
	m_tableWidget->setColumnWidth(n - 1, last);

	//任一列的内容若比按比例分配的宽度更宽，就把该列撑开至内容宽度，
	//避免文本被省略号截断；列总宽超出视口时横向滚动条（ScrollBarAsNeeded）出现
	for (int i = 0; i < n && static_cast<size_t>(i) < m_colContentWidth.size(); ++i)
	{
		if (m_colContentWidth[i] > m_tableWidget->columnWidth(i))
		{
			m_tableWidget->setColumnWidth(i, m_colContentWidth[i]);
		}
	}
}

ReportManageHandleType RunningInfoMasterUi::OnRecvRunningInfo(LdDataType tDataType, OssJson& requestData)
{
	emit RunningInfoSignal(requestData);
	return ReportManage_Continue;
}

void RunningInfoMasterUi::OnRunningInfo(OssJson runningInfo)
{
	if (m_tableWidget == nullptr)
	{
		return;
	}

	const int colCount = m_showColumns.size();
	const int row = m_tableWidget->rowCount();
	m_tableWidget->insertRow(row);
	const QFontMetrics fm(m_tableWidget->font());
	for (int col = 0; col < colCount; ++col)
	{
		const char* value = infoValue(runningInfo, m_showColumns[col]);
		QTableWidgetItem* pItem = new QTableWidgetItem(value);
		m_tableWidget->setItem(row, col, pItem);
		//按文本宽度估算该列所需宽度（取历史最大值），供 applyColumnWidths 撑开列宽
		if (static_cast<size_t>(col) < m_colContentWidth.size())
		{
			const int w = fm.horizontalAdvance(value) + 8;   //+8 预留单元格内边距
			if (w > m_colContentWidth[col])
			{
				m_colContentWidth[col] = w;
				//刷新列宽：内容超宽的列会被撑开，列总宽超出视口时出现横向滚动条
				applyColumnWidths();
			}
		}
	}

	if (row > m_maxLine)
	{
		m_tableWidget->removeRow(row - m_maxLine);
	}

	m_tableWidget->scrollToBottom();
}



OSS_EXTERN_BEG
static OssVersion g_version = {
	"V5.0.0.0",
	"runningInfoView",
	"wjh",
	__DATE__ " " __TIME__,
	"create runningInfoView driver,wjh 2026.12.7\n"
	"\n"
};

LABEL_UI_ENTRY(RunningInfoMasterUi)
OSS_EXTERN_END
