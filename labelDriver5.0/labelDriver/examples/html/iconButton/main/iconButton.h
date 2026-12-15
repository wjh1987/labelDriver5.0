#pragma once
#include "labelUiBase.hpp"
#include <QPixmap>
#include <QString>
#include <QTimer>
#include <QMouseEvent>
#include <QEnterEvent>

/**
 *      图标按钮
 *      1、整个控件展示 cfg 中 icon 指定的图片
 *      2、mode="button"      按一次按 button.ui 的方式发送一次命令
 *         mode="checkBox"    按一次选中，再按一次取消，每次状态变化按 checkBox.ui 的方式发送命令
 *      3、鼠标停留 2 秒未点击则显示 cfg 中 tips 指定的提示，鼠标移开后消失
 */
class IconButton : public LabelUiBase
{
	Q_OBJECT

public:
	IconButton(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~IconButton();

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

	/**
	 *      绘制图标与选中覆盖膜
	 */
	virtual void paintEvent(QPaintEvent* event) override;

	virtual void enterEvent(QEnterEvent* event) override;
	virtual void leaveEvent(QEvent* event) override;
	virtual void mousePressEvent(QMouseEvent* event) override;
	virtual void mouseReleaseEvent(QMouseEvent* event) override;

public slots:
	/**
	 *      鼠标停留在控件上达到提示延时
	 */
	void OnTipTimeout();

public:
	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

private:
	/**
	 *      button 模式下按 button.ui 的方式发送一次命令
	 */
	void sendButtonCommand();

	/**
	 *      checkBox 模式下发送状态命令，checked：1 选中，0 未选中
	 */
	void sendCheckCommand(int checked);

	/**
	 *      按当前控件大小重新生成显示用的图标
	 */
	void updateScaledIcon();

	/**
	 *      取消提示
	 */
	void hideTips();

private:
	QPixmap		m_icon;			//原始图标
	QPixmap		m_scaledIcon;	//缩放后用于显示的图标
	QString		m_iconPath;
	QString		m_tips;
	QTimer*		m_tipTimer = nullptr;
	bool		m_bCheckMode = false;	//true：checkBox 模式，false：button 模式
	bool		m_bChecked = false;
	bool		m_bPressed = false;
};
