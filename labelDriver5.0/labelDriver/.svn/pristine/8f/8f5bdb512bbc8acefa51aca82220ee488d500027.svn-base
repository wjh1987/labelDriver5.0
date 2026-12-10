#pragma once
#include "labelUiBase.hpp"
#include <qpushbutton.h>

class PageViewUi : public LabelUiBase
{
	Q_OBJECT

public:
	PageViewUi(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice);
	virtual ~PageViewUi();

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


	/**
	 *		显示当前界面
	 */
	void showCurrentPage(int page);
public slots:
	/**
	 *		显示上一页
	 */
	void onShowPrePage();

	/**
	 *		显示下一页
	 */
	void onShowNextPage();

private:
	QPushButton* m_preButton;
	QPushButton* m_nextButton;
	std::vector<LabelUiBase*> m_subPages;
	int		m_iCurrentPage = -1;
};


