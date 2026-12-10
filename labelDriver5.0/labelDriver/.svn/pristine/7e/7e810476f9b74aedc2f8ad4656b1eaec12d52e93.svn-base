#pragma once
#include "labelUiBase.hpp"
#include <QTableWidget>

/**
 * JSON 列表显示控件。
 *
 * 通过 showListData 消息显示列表数据，wparam 为 OssJson*，格式：
 * {
 *     "titles":["T1","T2"],
 *     "showIndex":true,
 *     "datas":[
 *         ["R1-C1","R1-C2"],
 *         ["R2-C1","R2-C2"]
 *     ]
 * }
 *   - titles：列表的标题头；
 *   - showIndex：是否在数据列之前显示序号列；
 *   - datas：每个元素代表一行，与 titles 中的元素一一对应。
 */
class JsonList : public LabelUiBase
{
public:
	JsonList(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~JsonList();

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

protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

	/**
	 *		显示列表数据
	 * *@wparam		(OssJson*)列表数据
	 * *@lparam		暂时不用
	 */
	int OnShowListData(WParam wparam, LParam lparam);

	/**
	 *		设置当前选中行
	 * *@wparam		(OssJson*)选中数据：{"selectedIndex":行索引}，行索引从 0 开始
	 * *@lparam		暂时不用
	 */
	int OnSetCurrentShow(WParam wparam, LParam lparam);

private:
	/**
	 *		json 值转换为显示文本
	 */
	QString jsonValueToText(const OssJson& value) const;

	/**
	 *		选中项改变：向 to 指定的设备发送 toMsg 命令
	 */
	void onItemSelectionChanged();

	QTableWidget* m_tableWidget = nullptr;

	//选中项改变时接收命令的设备（to 指定的设备）
	LabelDeviceBase* m_toDevice = nullptr;

	//程序修改选中项时抑制选中改变通知，避免回发命令
	bool m_suppressSelectChanged = false;
};
