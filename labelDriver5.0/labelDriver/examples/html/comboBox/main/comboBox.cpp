// ./comboBox/ComboBox.cpp : 下拉组合框 UI 驱动
//
#include "comboBox.h"
#include <ossDir.h>
#include <ossDll.h>
#include <ossString.h>
#include <ossList.h>
#include <QPainter>
#include <QMouseEvent>
#include <QPolygon>
#include <QCursor>
#include <QCoreApplication>
#include <cstring>
#include "labelDeviceBase.hpp"

namespace
{
	//下拉项最小高度
	const int kMinItemHeight = 40;

	//下拉列表背景板
	class ComboPanel : public QWidget
	{
	public:
		explicit ComboPanel(QWidget* pParent) :QWidget(pParent)
		{
			//不响应鼠标，点击落到下面的下拉项
			setAttribute(Qt::WA_TransparentForMouseEvents);
		}

	protected:
		void paintEvent(QPaintEvent* event) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), QColor(0xFF, 0xFF, 0xFF));
			painter.setPen(QColor(0x9A, 0x9A, 0x9A));
			painter.drawRect(rect().adjusted(0, 0, -1, -1));
		}
	};

	//选中项的半透明遮罩
	class ComboOverlay : public QWidget
	{
	public:
		explicit ComboOverlay(QWidget* pParent) :QWidget(pParent)
		{
			//鼠标穿透到下拉项，由事件过滤器处理选中
			setAttribute(Qt::WA_TransparentForMouseEvents);
			setAttribute(Qt::WA_NoSystemBackground);
		}

	protected:
		void paintEvent(QPaintEvent* event) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), QColor(0x40, 0x80, 0xC0, 80));
		}
	};

	//鼠标悬停项的高亮遮罩：与选中遮罩使用不同颜色
	class ComboHoverOverlay : public QWidget
	{
	public:
		explicit ComboHoverOverlay(QWidget* pParent) :QWidget(pParent)
		{
			setAttribute(Qt::WA_TransparentForMouseEvents);
			setAttribute(Qt::WA_NoSystemBackground);
		}

	protected:
		void paintEvent(QPaintEvent* event) override
		{
			QPainter painter(this);
			painter.fillRect(rect(), QColor(0xFF, 0xB0, 0x30, 70));
		}
	};
}

BEGIN_OSS_MESSAGE_MAP(ComboBox, LabelUiBase)
	OSS_COMMAND("addSubWidget", ComboBox::OnAddSubWidget)
	OSS_COMMAND("removeSubWidget", ComboBox::OnRemoveSubWidget)
END_OSS_MESSAGE_MAP()

ComboBox::ComboBox(QWidget* pParentDdfwUi, LabelDeviceBase* pParentDevice)
	:LabelUiBase(pParentDdfwUi, pParentDevice)
{
}

ComboBox::~ComboBox()
{
	//先把下拉项移出弹窗，避免随弹窗一起销毁
	for (size_t i = 0; i < m_childList.size(); i++)
	{
		m_childList[i]->hide();
		m_childList[i]->setParent(parentWidget());
	}

	qApp->removeEventFilter(this);

	//弹窗销毁时一并释放背景板与遮罩
	if (m_popup)
	{
		delete m_popup;
		m_popup = nullptr;
	}
	m_panel = nullptr;
	m_overlay = nullptr;
	m_hoverOverlay = nullptr;
}

/**
 *      初始化实例的方法
 */
bool ComboBox::DeviceInit(OssJson& initJson)
{
	if (!LabelUiBase::DeviceInit(initJson))
	{
		return false;
	}

	m_expanded = false;
	m_selectedIndex = 0;

	return true;
}

/**
*      逆初始化方法
*/
bool ComboBox::DeviceDeinit()
{
	//逆初始化时隐藏下拉内容
	for (size_t i = 0; i < m_childList.size(); i++)
	{
		m_childList[i]->hide();
	}

	m_expanded = false;
	if (m_popup)
	{
		m_popup->hide();
	}

	return LabelUiBase::DeviceDeinit();
}

/**
 *      开始主线程
 */
bool ComboBox::DeviceStart()
{
	bool result = LabelUiBase::DeviceStart();

	//解析目标设备：选中项改变后向其发送命令
	const char* pcTo = m_property["to"].asCString();
	m_toDevice = nullptr;
	if (pcTo != nullptr && pcTo[0] != 0)
	{
		m_toDevice = GetDeviceById(pcTo);
		if (m_toDevice == nullptr)
		{
			WriteLog("comboBox toDevice is nullptr:%s\n", pcTo);
		}
	}

	//selected：默认选中序号，超出下拉列表个数时默认为 0
	m_selectedIndex = m_property["selected"].asInt();
	if (m_selectedIndex < 0 || m_selectedIndex >= (int)m_childList.size())
	{
		m_selectedIndex = 0;
	}

	//此时子窗口已创建完成，按收起状态摆放
	m_expanded = false;
	updateSubWidgets();

	return result;
}

/**
 *      停止主线程
 */
bool ComboBox::DeviceStop()
{
	return LabelUiBase::DeviceStop();
}

/**
 *		展开/收起下拉窗口
 */
void ComboBox::setExpanded(bool expanded)
{
	if (m_childList.empty())
	{
		m_expanded = false;
	}
	else
	{
		m_expanded = expanded;
	}

	//展开时监听全局鼠标移动，用于悬停高亮
	if (m_expanded)
	{
		qApp->installEventFilter(this);
	}
	else
	{
		qApp->removeEventFilter(this);
		if (m_popup)
		{
			m_popup->hide();
		}
	}

	updateSubWidgets();
}

/**
 *		当前是否处于展开状态
 */
bool ComboBox::IsExpanded() const
{
	return m_expanded;
}

/**
 *		当前选中项索引，没有子窗口时返回 -1
 */
int ComboBox::GetSelectedIndex() const
{
	if (m_childList.empty())
	{
		return -1;
	}
	return m_selectedIndex;
}

/**
 *      窗口改变尺寸
 */
void ComboBox::resizeEvent(QResizeEvent* event)
{
	updateSubWidgets();
}

/**
 *      绘制背景、边框与下拉按钮
 */
void ComboBox::paintEvent(QPaintEvent* event)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);

	//背景与边框
	painter.fillRect(rect(), QColor(0xF0, 0xF0, 0xF0));
	painter.setPen(QColor(0x9A, 0x9A, 0x9A));
	painter.drawRect(rect().adjusted(0, 0, -1, -1));

	//下拉按钮分隔线
	int buttonLeft = width() - s_buttonWidth;
	painter.drawLine(buttonLeft, 1, buttonLeft, height() - 2);

	//下拉箭头：展开时朝上
	int centerX = buttonLeft + s_buttonWidth / 2;
	int centerY = height() / 2;
	QPolygon arrow;
	if (m_expanded)
	{
		arrow << QPoint(centerX - 5, centerY + 3)
			<< QPoint(centerX + 5, centerY + 3)
			<< QPoint(centerX, centerY - 3);
	}
	else
	{
		arrow << QPoint(centerX - 5, centerY - 3)
			<< QPoint(centerX + 5, centerY - 3)
			<< QPoint(centerX, centerY + 3);
	}
	painter.setPen(Qt::NoPen);
	painter.setBrush(QColor(0x40, 0x40, 0x40));
	painter.drawPolygon(arrow);
}

/**
 *      点击下拉按钮切换展开状态
 */
void ComboBox::mousePressEvent(QMouseEvent* event)
{
	if (event->button() == Qt::LeftButton)
	{
		//子窗口覆盖的区域会由事件过滤器处理，这里处理下拉按钮所在区域
		setExpanded(!m_expanded);
	}

	LabelUiBase::mousePressEvent(event);
}

/**
 *      窗口隐藏时同步隐藏下拉项
 */
void ComboBox::hideEvent(QHideEvent* event)
{
	m_expanded = false;
	if (m_popup)
	{
		m_popup->hide();
	}

	qApp->removeEventFilter(this);

	LabelUiBase::hideEvent(event);
}

/**
 *      窗口显示时恢复收起状态
 */
void ComboBox::showEvent(QShowEvent* event)
{
	LabelUiBase::showEvent(event);

	m_expanded = false;
	updateSubWidgets();
}

/**
 *      拦截子窗口的点击，用于展开下拉和选中
 */
bool ComboBox::eventFilter(QObject* watched, QEvent* event)
{
	//展开状态下跟随鼠标，高亮鼠标所在的下拉项
	if (event->type() == QEvent::MouseMove && m_expanded)
	{
		updateHover(QCursor::pos());
		return LabelUiBase::eventFilter(watched, event);
	}

	if (event->type() == QEvent::MouseButtonPress && !m_childList.empty())
	{
		QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
		if (mouseEvent->button() == Qt::LeftButton)
		{
			//找到被点击的下拉项（点击可能落在子窗口内部的控件上）
			QWidget* watchedWidget = qobject_cast<QWidget*>(watched);
			int index = -1;
			if (watchedWidget != nullptr)
			{
				for (size_t i = 0; i < m_childList.size(); i++)
				{
					QWidget* pItem = m_childList[i];
					if (pItem == watchedWidget || pItem->isAncestorOf(watchedWidget))
					{
						index = (int)i;
						break;
					}
				}
			}

			if (index >= 0)
			{
				if (!m_expanded)
				{
					setExpanded(true);
				}
				else
				{
					bool changed = (index != m_selectedIndex);
					m_selectedIndex = index;
					setExpanded(false);

					if (changed)
					{
						onSelectionChanged(index, m_childList[index]);
					}
				}

				//选中动作已由组合框处理，不再传给子窗口
				return true;
			}
		}
	}

	return LabelUiBase::eventFilter(watched, event);
}

/**
 *      子窗口初始化
 */
void ComboBox::onInitSubWidget(LabelUiBase* pSubWidget)
{
	if (pSubWidget == nullptr)
	{
		return;
	}

	//下拉项挂到父窗口下，才能显示到组合框区域之外
	pSubWidget->setParent(itemHost());
	pSubWidget->hide();

	m_childList.push_back(pSubWidget);
}

/**
 *      子窗口逆初始化
 */
void ComboBox::onDeinitSubWidget(LabelUiBase* pSubWidget)
{
	for (size_t i = 0; i < m_childList.size(); i++)
	{
		if (m_childList[i] == pSubWidget)
		{
			pSubWidget->hide();
			m_childList.erase(m_childList.begin() + i);

			if (m_childList.empty())
			{
				m_selectedIndex = 0;
			}
			else if (m_selectedIndex >= (int)m_childList.size())
			{
				m_selectedIndex = (int)m_childList.size() - 1;
			}
			break;
		}
	}
}

/**
 *		新增子窗口
 * *@wparam		(LabelUiBase*)子窗口指针
 * *@lparam		暂时不用
 */
int ComboBox::OnAddSubWidget(WParam wparam, LParam lparam)
{
	LabelUiBase* pSubWidget = (LabelUiBase*)wparam;

	onDeinitSubWidget(pSubWidget);
	onInitSubWidget(pSubWidget);
	updateSubWidgets();

	return MSG_OK;
}

/**
 *		删除指定子窗口
 * *@wparam		(LabelUiBase*)子窗口指针
 * *@lparam		暂时不用
 */
int ComboBox::OnRemoveSubWidget(WParam wparam, LParam lparam)
{
	LabelUiBase* pSubWidget = (LabelUiBase*)wparam;
	onDeinitSubWidget(pSubWidget);
	updateSubWidgets();

	return MSG_OK;
}

/**
 *		选中项改变时触发：向 to 指定的设备发送 toMsg 命令
 *		wparam 为 json（选中项 id 与序号），lparam 为配置的 lparam 转成的 json
 */
void ComboBox::onSelectionChanged(int index, LabelUiBase* pSelectedWidget)
{
	if (m_toDevice == nullptr || pSelectedWidget == nullptr)
	{
		return;
	}

	//wparam：json，包含当前选中项的 ID 与序号
	const char* pcSelectedId = pSelectedWidget->GetDeviceId();
	OssJson wparamJson("{}");
	wparamJson["id"].setValue(pcSelectedId != nullptr ? pcSelectedId : "");
	wparamJson["index"].setValue(index);
	OssJson& value = wparamJson["value"];
	value = pSelectedWidget->GetProperty()["value"];
	if (value.ValueType() != JSON_STRING_VAL)//如果value没有赋值，则使用text的值
	{
		value = pSelectedWidget->GetProperty()["text"];
	}

	OssJson& lparam  = m_property["lparam"];

	//未配置 toMsg 时使用默认命令
	const char* pcToMsg = m_property["toMsg"].asCString();
	if (pcToMsg == nullptr || pcToMsg[0] == 0)
	{
		pcToMsg = "selectChanaged";
	}

	m_toDevice->SendCommand(pcToMsg, (WParam)&wparamJson, (LParam)&lparam);
}

/**
 *		下拉项与遮罩的承载窗口
 *		使用顶层窗口，避免被固定高度的父容器（如 horizontalBox）裁剪
 */
QWidget* ComboBox::itemHost()
{
	QWidget* pHost = window();
	if (pHost == nullptr)
	{
		pHost = parentWidget();
	}
	if (pHost == nullptr)
	{
		pHost = this;
	}
	return pHost;
}

/**
 *		下拉弹窗
 *		使用独立顶层窗口承载下拉项，保证显示在主窗口及其原生子窗口之上
 */
QWidget* ComboBox::popupHost()
{
	if (m_popup == nullptr)
	{
		m_popup = new QWidget(window(), Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
		m_popup->setAttribute(Qt::WA_TranslucentBackground);
		m_popup->setAttribute(Qt::WA_ShowWithoutActivating);

		m_panel = new ComboPanel(m_popup);
		m_overlay = new ComboOverlay(m_popup);
		m_hoverOverlay = new ComboHoverOverlay(m_popup);
		m_panel->hide();
		m_overlay->hide();
		m_hoverOverlay->hide();
	}
	return m_popup;
}

/**
 *		组合框中显示选中项的区域
 */
QRect ComboBox::displayRect() const
{
	int displayWidth = width() - s_buttonWidth;
	if (displayWidth < 0)
	{
		displayWidth = 0;
	}
	return QRect(0, 0, displayWidth, height());
}

/**
 *		单个下拉项的高度，最低 40 像素
 */
int ComboBox::itemHeight(const LabelUiBase* pSubWidget) const
{
	const OssJson& property = pSubWidget->GetProperty();
	int height = property["height"].asInt();
	if (height < kMinItemHeight)
	{
		height = kMinItemHeight;
	}
	return height;
}

/**
 *		下拉方向：向下返回 true
 */
bool ComboBox::isDropDownDirection(int totalHeight) const
{
	//按整个主窗口的空间判断展开方向
	QWidget* pHost = window();
	if (pHost == nullptr)
	{
		return true;
	}

	QPoint pos = mapTo(pHost, QPoint(0, 0));
	int spaceBelow = pHost->height() - (pos.y() + height());
	int spaceAbove = pos.y();

	//默认向下；向下显示不全时，选剩余空间更大的方向
	if (spaceBelow >= totalHeight)
	{
		return true;
	}
	return spaceBelow >= spaceAbove;
}

/**
 *		安装事件过滤器到子窗口及其内部控件
 */
void ComboBox::installItemFilter(QWidget* pWidget)
{
	if (pWidget == nullptr)
	{
		return;
	}

	pWidget->installEventFilter(this);

	const QList<QWidget*> children = pWidget->findChildren<QWidget*>();
	for (int i = 0; i < children.size(); i++)
	{
		children[i]->installEventFilter(this);
	}
}

/**
 *		按当前展开状态重新摆放子窗口、背景板与遮罩
 */
void ComboBox::updateSubWidgets()
{
	if (m_childList.empty() || !isVisible())
	{
		return;
	}

	if (m_selectedIndex < 0 || m_selectedIndex >= (int)m_childList.size())
	{
		m_selectedIndex = 0;
	}

	if (!m_expanded)
	{
		updateCollapsedWidgets();
		return;
	}

	updateExpandedWidgets();
}

/**
 *		收起状态：仅显示选中项，右侧保留下拉按钮
 */
void ComboBox::updateCollapsedWidgets()
{
	//收起时隐藏下拉弹窗
	if (m_popup)
	{
		m_popup->hide();
	}

	QWidget* pHost = itemHost();
	QRect display = displayRect();
	QRect hostRect(mapTo(pHost, display.topLeft()), display.size());

	for (size_t i = 0; i < m_childList.size(); i++)
	{
		LabelUiBase* pSubWidget = m_childList[i];
		if ((int)i == m_selectedIndex)
		{
			if (pSubWidget->parentWidget() != pHost)
			{
				pSubWidget->setParent(pHost);
			}
			pSubWidget->setGeometry(hostRect);
			pSubWidget->show();
			pSubWidget->raise();
			installItemFilter(pSubWidget);
		}
		else
		{
			pSubWidget->hide();
		}
	}
}

/**
 *		展开状态：下拉项摆放到独立顶层弹窗中，避免被其他窗口（含原生窗口）遮挡
 */
void ComboBox::updateExpandedWidgets()
{
	QWidget* pHost = popupHost();

	//按配置顺序纵向排列，高度取子窗口的 height 且不低于 40
	int totalHeight = 0;
	for (size_t i = 0; i < m_childList.size(); i++)
	{
		totalHeight += itemHeight(m_childList[i]);
	}

	//默认向下，空间不足时选择剩余空间更大的方向
	bool dropDown = isDropDownDirection(totalHeight);
	int offsetY = dropDown ? height() : -totalHeight;

	//弹窗使用全局坐标定位，作为独立顶层窗口显示在主窗口之上
	m_popup->setGeometry(QRect(mapToGlobal(QPoint(0, offsetY)), QSize(width(), totalHeight)));

	m_itemRects.clear();
	QRect selectedRect;
	int y = 0;
	for (size_t i = 0; i < m_childList.size(); i++)
	{
		LabelUiBase* pSubWidget = m_childList[i];
		int childHeight = itemHeight(pSubWidget);
		QRect itemRect(0, y, width(), childHeight);

		//下拉项挂到弹窗下，才能显示到组合框区域之外
		if (pSubWidget->parentWidget() != pHost)
		{
			pSubWidget->setParent(pHost);
		}
		pSubWidget->setGeometry(itemRect);
		pSubWidget->show();
		pSubWidget->raise();
		installItemFilter(pSubWidget);

		//记录下拉项在弹窗中的位置，供悬停判定
		m_itemRects.push_back(itemRect);

		if ((int)i == m_selectedIndex)
		{
			selectedRect = itemRect;
		}

		y += childHeight;
	}

	//列表背景板放在最下层
	m_panel->setGeometry(QRect(0, 0, width(), totalHeight));
	m_panel->show();
	m_panel->lower();

	//选中项覆盖半透明遮罩
	m_overlay->setGeometry(selectedRect);
	m_overlay->show();
	m_overlay->raise();

	//重新布局时先清除悬停高亮，再按当前鼠标位置刷新
	m_hoverOverlay->hide();
	if (!m_popup->isVisible())
	{
		m_popup->show();
	}
	m_popup->raise();

	updateHover(QCursor::pos());
}

/**
 *		按鼠标全局坐标更新下拉项的悬停高亮
 */
void ComboBox::updateHover(const QPoint& globalPos)
{
	if (m_hoverOverlay == nullptr || !m_expanded)
	{
		return;
	}

	QWidget* pHost = popupHost();
	if (pHost == nullptr)
	{
		return;
	}
	QPoint hostPos = pHost->mapFromGlobal(globalPos);

	int hoverIndex = -1;
	for (size_t i = 0; i < m_itemRects.size(); i++)
	{
		if (m_itemRects[i].contains(hostPos))
		{
			hoverIndex = (int)i;
			break;
		}
	}

	if (hoverIndex < 0)
	{
		m_hoverOverlay->hide();
		return;
	}

	//悬停遮罩压在下拉项之上，鼠标移出列表时隐藏
	m_hoverOverlay->setGeometry(m_itemRects[hoverIndex]);
	m_hoverOverlay->show();
	m_hoverOverlay->raise();
}

static OssVersion g_version={
	"V5.0.0.0",
	"comboBox",
	"wjh",
	__DATE__" " __TIME__,
	"recreate combo box ui driver 2026.12.8\n"
	"upgrade to labelDriver5.0.wjh 2026.12.6\n"
	"create tab ui driver wmissing 2023.10.22\n"   //不能加逗号，多次信息一次增加
	"\n\n"
};

LABEL_UI_ENTRY(ComboBox)
