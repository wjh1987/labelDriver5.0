#pragma once
#include "labelUiBase.hpp"
#include <QListWidget>
#include <QStringListModel>
#include <QTableWidget>

class TitleUi : public LabelUiBase
{
	Q_OBJECT

public:
	TitleUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~TitleUi();

	/**
	 *      初始化实例的方法
	 */
	virtual bool DeviceInit(OssJson& initJson) override;

	/**
   *      逆初始化方法
   */
	virtual bool DeviceDeinit() override;
	
	//声明消息映射表
	DECLARE_OSS_MESSAGE_MAP()

	/**
		*		设置标题
		*/
	int OnSetTitle(WParam wParam, LParam lParam);

public Q_SLOTS:
	void setTitle(QString title);

Q_SIGNALS:
	void setTitleSig(QString title);

private:
	OssString m_strTitle;
};


