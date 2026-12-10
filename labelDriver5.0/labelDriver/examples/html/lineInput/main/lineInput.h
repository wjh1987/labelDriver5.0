#pragma once
#include "labelUiBase.hpp"
#include <QTabWidget >
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <qlineedit.h>
#include <QLabel>


//division
class LineInput : public LabelUiBase
{
	Q_OBJECT
public:
	LineInput(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~LineInput();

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

protected:
	/**
	 *      窗口改变尺寸
	 */
	virtual void resizeEvent(QResizeEvent* event) override;

signals:

public slots:
	/**
	 *		浏览文件
	 */
	void OnEditFinished();
public:
	

	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP();

	/**
		*		设置Text
		*/
	int OnSetText(WParam wParam, LParam lParam);

	/**
	 *		获取text
	 */
	int OnGetText(WParam wParam, LParam lParam);

	void sendToReceiver(const char* text);
private:
	QLineEdit* m_edit = nullptr;
	LabelDeviceBase* m_toDevice = nullptr;
};


