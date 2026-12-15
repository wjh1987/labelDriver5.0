#pragma once

#include "labelUiBase.hpp"

#include <QTreeWidget>
#include <vector>

class QTreeWidgetItem;

/**
 * 分组属性面板 UI 驱动（cfg 标签 <show3DGroupProperty>）。
 *
 * 以树形展示 show3D 的全部分组层级：
 *   - 初始通过向 to 指定的设备发送 getProject 命令拉取；
 *   - 之后接收 show3D 的分组变更通知（命令 refreshGroups，WParam 为
 *     分组信息 OssJson 对象地址，格式同 getProject 输出，含 children 层级）自动刷新。
 *
 * 每个树节点提供两列复选框：
 *   - 显示(visible)
 *   - 边线(showEdge)
 * 勾选父节点时，会把该属性批量应用到其所有后代节点（向 show3D 发送 setProject，
 * set 动作中包含多个分组）。
 *
 * 分组来源于文件时，倒数第二列显示文件图标；路径不在树中直接展示，
 * 鼠标点击该图标会在光标处上浮显示该分组对应的文件路径。
 * 每个分组行末有一个删除图标，点击后删除该分组及其子分组（show3D 同步移除对应模型）。
 *
 * cfg 属性：
 *   to    提供/接收分组数据的设备 ID（通常为 show3D）
 */
class Show3DGroupProperty : public LabelUiBase
{
public:
	Show3DGroupProperty(QWidget* parentWidget, LabelDeviceBase* pParentDevice);
	virtual ~Show3DGroupProperty();

	virtual bool DeviceInit(OssJson& initJson) override;
	virtual bool DeviceDeinit() override;
	virtual bool DeviceStart() override;

protected:
	virtual void resizeEvent(QResizeEvent* event) override;

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

	/**
	 * 刷新分组树
	 * @wparam    (OssJson*)分组信息对象地址（含层级的 getProject 输出，不再解析字符串）
	 */
	int OnRefreshGroups(WParam wparam, LParam lparam);

private:
	/**
	 * 从 groups 数组（OssJson）递归重建整棵树
	 */
	void buildTree(const OssJson& groups);

	/**
	 * 由单个分组节点（含 children）递归构建 QTreeWidgetItem
	 */
	QTreeWidgetItem* buildNode(const OssJson& group);

	/**
	 * 收集 item 及其所有后代的分组 id
	 */
	void collectSubtreeIds(QTreeWidgetItem* item, std::vector<int>& ids) const;

	/**
	 * 向 show3D 发送批量 setProject 命令（set 动作中包含多个分组）
	 */
	void sendBatchSet(const std::vector<int>& ids, bool setVisible, bool visible
		, bool setEdge, bool edge);

	/**
	 * 主动向 show3D 请求一次分组数据并刷新树
	 */
	void requestRefresh();

	/**
	 * 向 show3D 拉取一次分组数据；结果为空时按次数重试（目标设备可能尚未完成初始化）
	 */
	void refreshFromDevice();

	/**
	 * 复选框状态变化：把该列属性批量应用到当前节点及其所有子节点
	 */
	void onItemChanged(QTreeWidgetItem* item, int column);

	/**
	 * 点击文件名图标：在光标处上浮显示该分组对应的文件路径；
	 * 点击根节点行末的保存图标时导出分组信息
	 */
	void onItemClicked(QTreeWidgetItem* item, int column);

	/**
	 * 删除指定分组及其全部子分组：向 show3D 发送 setProject 的 remove 动作，
	 * show3D 会同步从 3D 场景移除对应模型
	 */
	void deleteGroup(QTreeWidgetItem* item);

	/**
	 * 双击名称列：进入名称编辑状态
	 */
	void onItemDoubleClicked(QTreeWidgetItem* item, int column);

	/**
	 * 把当前分组信息以 json 形式保存到用户选择的文件
	 */
	void saveGroupsToFile();

	/**
	 * 打开之前保存的工程文件：解析后以 OssJson 对象地址发给 show3D（showProject）
	 */
	void openProjectFile();

	/**
	 * 加载指定工程文件并交给 show3D 显示（打开图标与 cfg 的 defaultProject 共用）
	 */
	bool loadProjectFile(const QString& path);

	/**
	 * 加载 cfg 的 defaultProject（只执行一次）
	 */
	void loadDefaultProjectOnce();

	/**
	 * 拖拽完成：把被拖拽分组（含其子节点）挂到新的父分组下，并插到同级指定位置
	 *@draggedId   被拖拽的分组 id
	 *@newParentId 新的父分组 id（0 表示顶级）
	 *@beforeId    插入到该同级分组之前（0 表示排到同级最后）
	 */
	void onItemMoved(int draggedId, int newParentId, int beforeId);

	/**
	 * 外部模型文件拖入树中：让 show3D 按文件新建分组并显示，插到指定位置
	 *@filePath    模型文件路径（stl 或 ply）
	 *@parentId    新分组的父分组 id（0 表示顶级）
	 *@beforeId    插到该同级分组之前（0 表示追加到该级最后）
	 */
	void onFileDropped(const QString& filePath, int parentId, int beforeId);

	QTreeWidget* m_tree = nullptr;
	LabelDeviceBase* m_toDevice = nullptr;	//分组数据来源设备（cfg 的 to）
	bool m_suppressItemChanged = false;		//重建树时抑制复选框变化回发
	int m_refreshRetry = 0;					//空结果重试次数
	bool m_initialPulled = false;			//是否已完成首次数据拉取
	bool m_defaultProjectLoaded = false;	//是否已加载 cfg 的默认工程
	int m_rowHeight = 24;					//树节点行高（按默认行高放大 1.5 倍）
};
