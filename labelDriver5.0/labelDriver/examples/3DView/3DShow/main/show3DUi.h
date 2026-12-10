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
	 * 按文件路径显示模型（WParam 为文件路径，转到 UI 线程执行）
	 */
	int OnShowModelByFilePath(WParam wParam, LParam lParam);

	/**
	 * 按文件路径添加线段模型（WParam 为文件路径，转到 UI 线程执行）
	 */
	int OnShowSegmentByFilePath(WParam wParam, LParam lParam);

	/**
	 * 显示/隐藏模型边线（WParam：1 显示，0 隐藏，不影响单独加载的线段）
	 */
	int OnShowEdge(WParam wParam, LParam lParam);

	/**
	 * 显示/隐藏鼠标单击选中的点/面片信息（WParam：1 显示，0 隐藏）
	 */
	int OnShowInfo(WParam wParam, LParam lParam);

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

private:
	Model3DWidget* m_view;
};
