// ./jsonList/JsonList.cpp : JSON 列表显示控件
//
#include "jsonList.h"
#include <ossDll.h>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QTableWidgetItem>

BEGIN_OSS_MESSAGE_MAP(JsonList, LabelUiBase)
	OSS_COMMAND("showListData", JsonList::OnShowListData)
	OSS_COMMAND("setCurrentShow", JsonList::OnSetCurrentShow)
END_OSS_MESSAGE_MAP()

JsonList::JsonList(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
	:LabelUiBase(pParentDdfwUi, pParentDevice)
{
	m_tableWidget = new QTableWidget(0, 0, this);
	m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
	m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);

	//序号由 showIndex 决定是否显示，不使用 Qt 自带的行号
	m_tableWidget->verticalHeader()->setVisible(false);
	m_tableWidget->horizontalHeader()->setStretchLastSection(true);

	//选中项颜色：失去焦点后仍保持明显的选中状态
	QPalette tablePalette = m_tableWidget->palette();
	tablePalette.setColor(QPalette::Active, QPalette::Highlight, QColor(0x2D, 0x7D, 0xF6));
	tablePalette.setColor(QPalette::Active, QPalette::HighlightedText, QColor(0xFF, 0xFF, 0xFF));
	tablePalette.setColor(QPalette::Inactive, QPalette::Highlight, QColor(0x7F, 0xA8, 0xE8));
	tablePalette.setColor(QPalette::Inactive, QPalette::HighlightedText, QColor(0xFF, 0xFF, 0xFF));
	m_tableWidget->setPalette(tablePalette);

	//选中项改变后，向 to 指定的设备发送 toMsg 命令
	connect(m_tableWidget, &QTableWidget::itemSelectionChanged, this, &JsonList::onItemSelectionChanged);
}

JsonList::~JsonList()
{
	if (m_tableWidget)
	{
		delete m_tableWidget;
		m_tableWidget = nullptr;
	}
}

/**
 *      初始化实例的方法
 */
bool JsonList::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	return true;
}

/**
*      逆初始化方法
*/
bool JsonList::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

/**
 *      开始主线程
 */
bool JsonList::DeviceStart()
{
	if (!LabelUiBase::DeviceStart())
	{
		return false;
	}

	//解析目标设备：选中项改变后向其发送命令
	const char* pcTo = m_property["to"].asCString();
	m_toDevice = nullptr;
	if (pcTo != nullptr && pcTo[0] != 0)
	{
		m_toDevice = GetDeviceById(pcTo);
		if (m_toDevice == nullptr)
		{
			WriteLog("jsonList toDevice is nullptr:%s\n", pcTo);
		}
	}

	return true;
}

/**
 *      窗口改变尺寸
 */
void JsonList::resizeEvent(QResizeEvent* event)
{
	LabelUiBase::resizeEvent(event);

	if (m_tableWidget)
	{
		m_tableWidget->move(0, 0);
		m_tableWidget->resize(width(), height());
	}
}

/**
 *		显示列表数据
 */
int JsonList::OnShowListData(WParam wparam, LParam lparam)
{
	OssJson* pListData = (OssJson*)wparam;
	if (pListData == nullptr || m_tableWidget == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	OssJson& titles = (*pListData)["titles"];
	OssJson& datas = (*pListData)["datas"];
	bool showIndex = (*pListData)["showIndex"].asBool();

	int iTitleCount = (titles.ValueType() == JSON_ARRAY_VAL) ? titles.Size() : 0;

	//标题头：显示序号时在最前面增加“序号”列
	QStringList headerList;
	if (showIndex)
	{
		headerList << "序号";
	}
	for (int i = 0; i < iTitleCount; i++)
	{
		headerList << jsonValueToText(titles[i]);
	}

	//重建表格会清除选中项，抑制选中改变通知
	m_suppressSelectChanged = true;

	m_tableWidget->clear();

	//没有标题头也没有序号时，不显示任何列
	if (headerList.isEmpty())
	{
		m_tableWidget->setRowCount(0);
		m_tableWidget->setColumnCount(0);
		m_suppressSelectChanged = false;
		return MSG_OK;
	}

	m_tableWidget->setColumnCount(headerList.size());
	m_tableWidget->setHorizontalHeaderLabels(headerList);

	//datas 的每个元素代表一行
	int iRowCount = (datas.ValueType() == JSON_ARRAY_VAL) ? datas.Size() : 0;
	m_tableWidget->setRowCount(iRowCount);

	int iOffset = showIndex ? 1 : 0;
	for (int iRow = 0; iRow < iRowCount; iRow++)
	{
		OssJson& rowData = datas[iRow];

		//序号列，从 1 开始
		if (showIndex)
		{
			QTableWidgetItem* pIndexItem = new QTableWidgetItem(QString::number(iRow + 1));
			pIndexItem->setTextAlignment(Qt::AlignCenter);
			pIndexItem->setFlags(pIndexItem->flags() & ~Qt::ItemIsEditable);
			m_tableWidget->setItem(iRow, 0, pIndexItem);
		}

		//数据列，与 titles 一一对应
		int iCellCount = (rowData.ValueType() == JSON_ARRAY_VAL) ? rowData.Size() : 0;
		for (int iCol = 0; iCol < iCellCount && iCol < iTitleCount; iCol++)
		{
			QTableWidgetItem* pItem = new QTableWidgetItem(jsonValueToText(rowData[iCol]));
			pItem->setFlags(pItem->flags() & ~Qt::ItemIsEditable);
			m_tableWidget->setItem(iRow, iCol + iOffset, pItem);
		}
	}

	m_tableWidget->resizeColumnsToContents();

	m_suppressSelectChanged = false;

	return MSG_OK;
}

/**
 *		设置当前选中行
 */
int JsonList::OnSetCurrentShow(WParam wparam, LParam lparam)
{
	OssJson* pData = (OssJson*)wparam;
	if (pData == nullptr || m_tableWidget == nullptr)
	{
		return MSG_EXECUTE_ERROR;
	}

	//selectedIndex 为行索引，从 0 开始
	int iSelectedIndex = (*pData)["selectedIndex"].asInt();
	int iRow = iSelectedIndex;
	if (iRow < 0 || iRow >= m_tableWidget->rowCount())
	{
		return MSG_EXECUTE_ERROR;
	}

	//程序设置选中项时不回发选中改变命令
	m_suppressSelectChanged = true;
	m_tableWidget->selectRow(iRow);
	m_suppressSelectChanged = false;

	//滚动到选中行
	QTableWidgetItem* pItem = m_tableWidget->item(iRow, 0);
	if (pItem != nullptr)
	{
		m_tableWidget->scrollToItem(pItem);
	}

	return MSG_OK;
}

/**
 *		选中项改变：向 to 指定的设备发送 toMsg 命令
 */
void JsonList::onItemSelectionChanged()
{
	if (m_suppressSelectChanged || m_toDevice == nullptr || m_tableWidget == nullptr)
	{
		return;
	}

	//未配置 toMsg 时不发送
	const char* pcToMsg = m_property["toMsg"].asCString();
	if (pcToMsg == nullptr || pcToMsg[0] == 0)
	{
		return;
	}

	QModelIndexList selectedRows = m_tableWidget->selectionModel()->selectedRows();
	if (selectedRows.isEmpty())
	{
		return;
	}

	//wparam：与 setCurrentShow 一致，selectedIndex 为行索引，从 0 开始
	OssJson wparamJson("{}");
	wparamJson["selectedIndex"].setValue(selectedRows.first().row());

	m_toDevice->SendCommand(pcToMsg, (WParam)&wparamJson, 0);
}

/**
 *		json 值转换为显示文本
 */
QString JsonList::jsonValueToText(const OssJson& value) const
{
	switch (value.ValueType())
	{
	case JSON_STRING_VAL:
	{
		const char* pcText = value.asCString();
		return QString::fromUtf8(pcText != nullptr ? pcText : "");
	}
	case JSON_INT_VAL:
		return QString::number(value.asLong());
	case JSON_DOUBLE_VAL:
		return QString::number(value.asDouble());
	case JSON_BOOLEAN_VAL:
		return value.asBool() ? "true" : "false";
	case JSON_NULL_VAL:
		return QString();
	default:
	{
		//数组、对象等类型直接转成 json 字符串显示
		char acText[1024];
		acText[0] = 0;
		value.ToJsonString(acText, sizeof(acText));
		return QString::fromUtf8(acText);
	}
	}
}

static OssVersion g_version = {
	"V5.0.0.0",
	"jsonList",
	"wjh",
	__DATE__" " __TIME__,
	"create json list ui driver. Ai 2026.12.8\n"
	"\n\n"
};

LABEL_UI_ENTRY(JsonList)
