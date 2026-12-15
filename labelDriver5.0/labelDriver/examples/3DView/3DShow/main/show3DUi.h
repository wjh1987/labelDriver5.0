#pragma once

#include "labelUiBase.hpp"

class Model3DWidget;

/**
 * 3D 模型显示 UI 驱动：仅显示模型、线段与点
 */
class Show3DUi : public LabelUiBase
{
public:
	Show3DUi(QWidget* parentWidget, LabelDeviceBase* pParentDevice);
	virtual ~Show3DUi();

	/**
	 *      初始化实例的方法
	 */
	virtual bool DeviceInit(OssJson& initJson) override;

	/**
	 *      逆初始化方法
	 */
	virtual bool DeviceDeinit() override;

	/**
	 *      启动后开启分组变更通知
	 */
	virtual bool DeviceStart() override;

protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

public:
	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP();

	/**
	 * 清除全部模型（消息可能来自非 UI 线程，转到 UI 线程执行）
	 */
	int OnClearAllModel(WParam wParam, LParam lParam);

	/**
	 * 恢复到初始视角（消息可能来自非 UI 线程，转到 UI 线程执行）
	 */
	int OnResetToHome(WParam wParam, LParam lParam);

	/**
	 * 按文件路径显示模型（WParam 为文件路径，转到 UI 线程执行）。
	 * LParam 为 Json 对象：
	 *   - clearAllModel 为 true 时先清除已显示的模型；
	 *   - parentId / beforeId 指定新分组的挂载位置（0 或缺省表示顶级追加，合并自原 addGroupByFile）。
	 * 仅支持 .stl / .ply，加载完成后发送分组改变通知。
	 */
	int OnShowModelByFilePath(WParam wParam, LParam lParam);

	/**
	 * 显示/隐藏模型边线（WParam：1 显示，0 隐藏，不影响单独加载的线段）
	 */
	int OnSetShowEdge(WParam wParam, LParam lParam);

	/**
	 * 显示/隐藏鼠标单击选中的点/面片信息（WParam：1 显示，0 隐藏）
	 */
	int OnSetShowInfo(WParam wParam, LParam lParam);

	/**
	 * 获取当前界面中显示的所有模型数据
	 * WParam 为 JH::Model 对象地址，把当前显示的三角面、线段与点填入该对象
	 */
	int OnGetModel(WParam wParam, LParam lParam);

	/**
	 * 直接显示模型数据(不经过文件)
	 * WParam 为 JH::Model 对象地址，把其中的三角面、线段与点显示到界面
	 */
	int OnShowModel(WParam wParam, LParam lParam);

	/**
	 * 设置/移除分组（工程级分组编辑）
	 * WParam 为 OssJson 对象地址（不再二次解析字符串）；
	 * key 为动作名称，value 为该动作的参数数组，一次可处理多个分组：
	 *   {
	 *     "set": [
	 *       { "id":int, "name":string, "visible":bool, "showEdge":bool,
	 *         "parentId":int, "beforeId":int },   // 各字段除 id 外均为可选
	 *       ...
	 *     ],
	 *     "remove": [ { "id":int }, ... ]         // 待移除的分组（连同其子分组）
	 *   }
	 * 全部动作应用完成后统一发送一次分组变更通知，保证外部树形结构与这里的分组信息一致。
	 * 成功返回 MSG_OK，参数错误或分组不存在返回 MSG_PARAM_ERROR。
	 */
	int OnSetProject(WParam wParam, LParam lParam);

	/**
	 * 获取当前所有分组信息（按层级组织）
	 * WParam 为 OssJson 对象地址，写入格式：
	 *   { "groups": [
	 *       { "id":int, "visible":bool, "showEdge":bool, "path":string, "children":[ <同结构递归> ] },
	 *       ...
	 *   ] }
	 * path 为该分组来源文件路径（无文件来源时为空字符串），仅随数据上报，不参与渲染。
	 */
	int OnGetProject(WParam wParam, LParam lParam);

	/**
	 * 显示新工程：WParam 为 OssJson 对象地址（已是解析后的对象，不再做二次解析）
	 * 对象格式为分组属性面板导出的工程内容：
	 *   { "groups": [ { "id":int, "name":string, "visible":bool, "showEdge":bool,
	 *                   "path":string, "children":[ <同结构递归> ] }, ... ] }
	 * 清空当前场景后，按该层级重新加载各分组的模型文件，并恢复名称/显示/边线状态。
	 */
	int OnShowProject(WParam wParam, LParam lParam);

	/**
	 * 保存全部模型：WParam 为保存目录（UTF-8 字符串），
	 * 把场景中所有分组按组名称导出到该目录：
	 * 含三角面的组存为 <组名>.stl，含线段/点的组存为 <组名>.ply
	 *@return 至少成功保存一个文件返回 MSG_OK
	 */
	int OnSaveAllModel(WParam wParam, LParam lParam);

private:
	/**
	 * 分组信息发生变化（新增/删除/属性改变）时调用，
	 * 向 cfg 配置的目标设备/命令发送通知（WParam 为分组信息 JSON 字符串，
	 * 格式同 getProject 的输出）。目标未配置时静默跳过。
	 */
	void notifyGroupChange();

	/**
	 * 按工程中的分组数组递归加载：有来源文件的分组创建为新分组，
	 * 并恢复名称、显示、边线状态；children 挂到该分组下
	 *@return 至少成功加载一个分组返回 true
	 */
	bool loadProjectGroups(const OssJson& groups, int parentId);

	Model3DWidget* m_view;
	bool m_notifyEnabled = false;	//DeviceStart 后置 true，避免初始化阶段误通知
};
