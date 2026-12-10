#pragma once
#include "ossDll.h"
#include "labelUiBase.hpp"

#ifdef HTML_EXPORT
	#define GRID_BOX_API  DLL_EXPORT
#else
	#define GRID_BOX_API  DLL_IMPORT
#endif

/**
 * 多宫格容器：把可用区域均分为 rows × cols 个格子，子窗口依次放入每个格子。
 *
 * 宫格数量由子窗口数量决定（4、6、9 宫格等）：
 *   - 未配置 rows/cols 时，按子窗口数量取接近正方形的排列（4→2×2，6→3×2，9→3×3）；
 *   - 可只配置 rows 或 cols，另一个按子窗口数量推算；
 *   - 两者都配置时以配置为准。
 *
 * 与 horizontalBox/verticalBox 不同，本模式下子窗口的
 * width/height/minWidth/maxWidth/minHeight/maxHeight 属性均无效，
 * 每个格子的大小只由容器尺寸和行列数决定。
 *
 * 留白属性：
 *   hSpace：左右相邻宫格之间的间隔（像素）
 *   vSpace：上下相邻宫格之间的间隔（像素）
 * 间隔放在格子之间，不占用容器四边，因此最外圈不加留白。
 */
GRID_BOX_API class GridBox : public LabelUiBase
{
public:
	GridBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~GridBox();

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

	/**
	 *      子窗口初始化
	 */
	virtual void onInitSubWidget(LabelUiBase* pSubWidget) override;

	/**
	 *      子窗口逆初始化
	 */
	virtual void onDeinitSubWidget(LabelUiBase* pSubWidget) override;

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

	/**
	 *		新增子窗口
	 * *@wparam		(LabelUiBase*)子窗口指针
	 * *@lparam		暂时不用
	 */
	int OnAddSubWidget(WParam wparam, LParam lparam);

	/**
	 *		删除指定子窗口
	 * *@wparam		(LabelUiBase*)子窗口指针
	 * *@lparam		暂时不用
	 */
	int OnRemoveSubWidget(WParam wparam, LParam lparam);

public:
	/**
	 *		按宫格调整子窗口位置与大小
	 */
	void adjustSubWidgetByGrid(int cx, int cy);

private:
	std::vector<LabelUiBase*>	m_childList;

	//配置指定的行列数，0 表示按子窗口数量自动推算
	int		m_rows = 0;
	int		m_cols = 0;

	//宫格之间的左右/上下间隔
	int		m_hSpace = 0;
	int		m_vSpace = 0;
};
