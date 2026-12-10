#pragma once
#include "labelUiBase.hpp"
#include <QPointer>
#include <vector>

/**
 * 下拉组合框：标签下的所有子标签窗口作为下拉项。
 *
 * 功能：
 *   - 点击下拉按钮或收起后的选中项，展开/收起下拉窗口；
 *   - 展开时子窗口按配置顺序纵向排列，每项最小高度 40 像素、宽度为组合框宽度；
 *   - 默认向下展开，向下空间不足以完整显示时，选择剩余空间更大的方向；
 *   - 选中项覆盖一层半透明遮罩；
 *   - 收起时选中项显示在组合框位置，右侧保留下拉按钮；
 *   - 选中项改变时触发 onSelectionChanged。
 */
class ComboBox : public LabelUiBase
{
public:
	ComboBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~ComboBox();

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
	 *		展开/收起下拉窗口
	 */
	void setExpanded(bool expanded);

	/**
	 *		当前是否处于展开状态
	 */
	bool IsExpanded() const;

	/**
	 *		当前选中项索引，没有子窗口时返回 -1
	 */
	int GetSelectedIndex() const;

protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

	/**
	 *      绘制背景、边框与下拉按钮
	 */
	virtual void paintEvent(QPaintEvent* event) override;

	/**
	 *      点击窗口中未被选中项覆盖的区域（下拉按钮）时切换展开状态
	 */
	virtual void mousePressEvent(QMouseEvent* event) override;

	/**
	 *      窗口隐藏时同步隐藏下拉项，避免切换页面后残留在窗口上
	 */
	virtual void hideEvent(QHideEvent* event) override;

	/**
	 *      窗口显示时恢复收起状态
	 */
	virtual void showEvent(QShowEvent* event) override;

	/**
	 *      拦截子窗口的点击，用于展开下拉和选中
	 */
	virtual bool eventFilter(QObject* watched, QEvent* event) override;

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

	/**
	 *		选中项改变时触发：向 to 指定的设备发送 toMsg 命令
	 *		wparam 为 json（选中项 id 与序号），lparam 为配置的 lparam 转成的 json
	 */
	virtual void onSelectionChanged(int index, LabelUiBase* pSelectedWidget);

private:
	//下拉按钮宽度
	static const int s_buttonWidth = 22;

	//下拉项与遮罩的承载窗口：使用顶层窗口，避免被组合框自身或中间容器裁剪
	QWidget* itemHost();

	//下拉弹窗（独立顶层窗口，保证显示在主窗口及原生子窗口之上）
	QWidget* popupHost();

	//组合框中显示选中项的区域（右侧为下拉按钮留空）
	QRect displayRect() const;

	//单个下拉项的高度，最低 40 像素
	int itemHeight(const LabelUiBase* pSubWidget) const;

	//按当前展开状态重新摆放子窗口、背景板与遮罩
	void updateSubWidgets();

	//收起状态的布局：选中项覆盖在组合框显示区域
	void updateCollapsedWidgets();

	//展开状态的布局：下拉项摆放到独立顶层弹窗中
	void updateExpandedWidgets();

	//下拉方向：向下返回 true
	bool isDropDownDirection(int totalHeight) const;

	//安装事件过滤器到子窗口及其内部控件，确保点击不会被子控件吞掉
	void installItemFilter(QWidget* pWidget);

	//按鼠标全局坐标更新下拉项的悬停高亮
	void updateHover(const QPoint& globalPos);

	std::vector<LabelUiBase*>	m_childList;

	//当前选中项索引
	int		m_selectedIndex = 0;

	//是否处于展开状态
	bool	m_expanded = false;

	//下拉弹窗：独立顶层窗口，展开时承载下拉项与遮罩
	QPointer<QWidget>	m_popup;

	//选中项的半透明遮罩
	QPointer<QWidget>	m_overlay;

	//鼠标悬停项的高亮遮罩（与选中遮罩颜色不同）
	QPointer<QWidget>	m_hoverOverlay;

	//下拉列表背景板
	QPointer<QWidget>	m_panel;

	//展开状态下各下拉项在父窗口中的区域，用于悬停判定
	std::vector<QRect>	m_itemRects;

	//to 指定的目标设备（选中项改变时向其发送命令）
	LabelDeviceBase*	m_toDevice = nullptr;
};
