#include "show3DGroupProperty.h"

#include <QCursor>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QMimeData>
#include <QPainter>
#include <QProxyStyle>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QTimer>
#include <QToolTip>
#include <QTreeWidgetItem>
#include <QVector>
#include <QtMath>

#include <functional>
#include <vector>

BEGIN_OSS_MESSAGE_MAP(Show3DGroupProperty, LabelUiBase)
	OSS_COMMAND("refreshGroups", Show3DGroupProperty::OnRefreshGroups)
END_OSS_MESSAGE_MAP()

namespace
{
	//分组列中保存文件路径的自定义数据角色
	const int PathRole = Qt::UserRole + 1;
	//各列索引：名称可编辑，ID 只读，末两列放文件/保存/打开图标
	const int NameColumn = 0;
	const int IdColumn = 1;
	const int VisibleColumn = 2;
	const int EdgeColumn = 3;
	const int IconColumn = 4;
	const int OpenColumn = 5;
	const int DeleteColumn = 6;	//行末删除图标列
	//分支列按层级缩进排布，深度为 0 的是根节点
	const int TreeIndentation = 16;
	//显示/边线列固定宽度（逻辑像素）
	const int CheckColumnWidth = 34;
	//ID 列固定宽度
	const int IdColumnWidth = 26;
	//图标列固定宽度（末两列各放一个图标）
	const int IconColumnWidth = 18;
	const int OpenColumnWidth = 18;
	const int DeleteColumnWidth = 18;
	//分组信息保存为 JSON 时的缓冲区大小
	const int SaveJsonBufSize = 4 * 1024 * 1024;
	//分支连接线颜色（浅蓝细虚线）
	const QColor BranchLineColor(126, 166, 238);
	//展开/收起按钮颜色（蓝色实心圆角方块，内部为白色加减号）
	const QColor BranchBoxColor(76, 140, 245);
	//展开/收起按钮边长（逻辑像素）
	const int BranchBoxSize = 11;

	/**
	 * 树形分支装饰：蓝色虚线连接线 + 蓝色方块加减号，不使用系统默认箭头
	 */
	class TreeBranchStyle : public QProxyStyle
	{
	public:
		using QProxyStyle::QProxyStyle;

		void drawPrimitive(PrimitiveElement element, const QStyleOption* option
			, QPainter* painter, const QWidget* widget = nullptr) const override
		{
			//分支区域完全自绘：虚线连接线 + 方框加减号，不使用系统默认箭头
			if (element == PE_IndicatorBranch && option != nullptr && painter != nullptr)
			{
				drawBranch(option, painter);
				return;
			}
			QProxyStyle::drawPrimitive(element, option, painter, widget);
		}

	private:
		/**
		 * 绘制分支：每级只有一条虚线，纵向虚线按行位置对齐相位，跨行连续
		 *
		 * Qt 对每个层级都会调用一次 PE_IndicatorBranch，顺序为"本级 → 逐级向外"：
		 *   - 本级（带 State_Item）：上一级列画竖线并在本行中点横向连到本级节点，本级画展开按钮；
		 *   - 祖先级：更深一级还有后续同级节点时，说明上一级的子节点连接线要继续向下，
		 *     因此竖线整行贯通，保证中途的子节点行不会把线断开。
		 */
		void drawBranch(const QStyleOption* option, QPainter* painter) const
		{
			const QStyleOptionViewItem* vopt = qstyleoption_cast<const QStyleOptionViewItem*>(option);
			if (vopt == nullptr)
			{
				return;
			}

			const QRect rect = option->rect;
			//坐标取 0.5 偏移，使 1px 虚线落在像素中心，避免发虚
			const qreal top = rect.top();
			const qreal bottom = rect.bottom();
			const qreal midX = rect.center().x() + 0.5;
			const qreal midY = rect.center().y() + 0.5;
			//分支列按层级缩进排布，深度为 0 的是根节点
			const int depth = rect.left() / TreeIndentation;
			const bool ownLevel = (option->state & State_Item) != 0;
			const bool hasChildren = (option->state & State_Children) != 0;
			const bool expanded = (option->state & State_Open) != 0;
			const bool moreSiblings = (option->state & State_Sibling) != 0;

			//缓存更深一级的同级标记：列按由深到浅绘制，处理本级列时用它判断是否继续向下
			if (ownLevel)
			{
				m_rowTop = top;
				m_deeperHasSibling = moreSiblings;
			}
			else if (top != m_rowTop)
			{
				m_rowTop = top;
				m_deeperHasSibling = false;
			}

			painter->save();
			painter->setRenderHint(QPainter::Antialiasing, true);
			painter->setBrush(Qt::NoBrush);

			if (!ownLevel)
			{
				//祖先列：更深一级节点还有后续同级节点时，上一级的连接线要穿过本行继续向下
				const bool continueDown = m_deeperHasSibling;
				m_deeperHasSibling = moreSiblings;
				if (continueDown)
				{
					painter->setPen(dashedPen(top));
					painter->drawLine(QPointF(midX, top), QPointF(midX, bottom));
				}
				painter->restore();
				return;
			}

			if (depth <= 0)
			{
				//根节点没有上一级，只画展开按钮及向下的子节点连接线
				if (hasChildren)
				{
					drawBox(painter, midX, midY, expanded);
					painter->setPen(dashedPen(midY));
					painter->drawLine(QPointF(midX, midY), QPointF(midX, bottom));
				}
				painter->restore();
				return;
			}

			//上一级列：竖线由上方接续下来（末个同级节点止于本行中点），并横向连到本级
			const qreal parentX = midX - TreeIndentation;
			const qreal lineEnd = hasChildren ? (midX - BranchBoxSize / 2.0 - 1) : rect.right();
			painter->setPen(dashedPen(top));
			painter->drawLine(QPointF(parentX, top), QPointF(parentX, moreSiblings ? bottom : midY));
			painter->drawLine(QPointF(parentX, midY), QPointF(lineEnd, midY));

			if (hasChildren)
			{
				drawBox(painter, midX, midY, expanded);
				//展开按钮向下延伸，与下一行的子节点连接线接上
				painter->setPen(dashedPen(midY));
				painter->drawLine(QPointF(midX, midY), QPointF(midX, bottom));
			}

			painter->restore();
		}

		/**
		 * 构造虚线画笔：相位按行位置对齐，保证相邻行的虚线首尾相接
		 */
		static QPen dashedPen(qreal phase)
		{
			static const qreal Period = 4.0;
			QPen pen(BranchLineColor, 1, Qt::CustomDashLine);
			pen.setDashPattern(QVector<qreal>() << 2 << 2);
			pen.setDashOffset(phase - qFloor(phase / Period) * Period);
			return pen;
		}

		//当前正在绘制的行顶部（同一行按由深到浅依次回调）
		mutable qreal m_rowTop = -1;
		//更深一级是否还有后续同级节点
		mutable bool m_deeperHasSibling = false;

		/**
		 * 绘制展开/收起按钮：蓝色圆角方块，展开为白色减号，收起为白色加号
		 */
		static void drawBox(QPainter* painter, qreal midX, qreal midY, bool expanded)
		{
			const QRectF box(midX - BranchBoxSize / 2.0, midY - BranchBoxSize / 2.0
				, BranchBoxSize, BranchBoxSize);
			painter->setPen(Qt::NoPen);
			painter->setBrush(BranchBoxColor);
			painter->drawRoundedRect(box, 2, 2);

			painter->setPen(QPen(Qt::white, 1));
			painter->setBrush(Qt::NoBrush);
			painter->drawLine(QPointF(box.left() + 3, midY), QPointF(box.right() - 3, midY));
			if (!expanded)
			{
				painter->drawLine(QPointF(midX, box.top() + 3), QPointF(midX, box.bottom() - 3));
			}
		}
	};

	/**
	 * 分组树：只允许把当前节点（含其子节点）整体拖动到其他节点下，或移动到上一级
	 */
	class GroupTreeWidget : public QTreeWidget
	{
	public:
		using QTreeWidget::QTreeWidget;

		//拖拽完成后的回调：被拖拽分组 id、新的父分组 id（0 表示顶级）
		//以及插入位置（插到该同级分组之前，0 表示排到同级最后）
		std::function<void(int, int, int)> itemMoved;

		//外部模型文件拖入后的回调：文件路径、父分组 id、插入位置
		std::function<void(const QString&, int, int)> fileDropped;

		/**
		 * 提交正在编辑的单元格。
		 * 重建树或开始拖拽前必须调用：否则 Qt 会以 RevertModelCache 隐式释放编辑器，
		 * 正在编辑的名称会被直接丢弃（表现为改名没同步到组信息）。
		 */
		void commitPendingEdit()
		{
			if (state() != QAbstractItemView::EditingState)
			{
				return;
			}
			QWidget* editor = viewport()->focusWidget();
			QAbstractItemDelegate* delegate = itemDelegate();
			const QModelIndex index = currentIndex();
			if (editor == nullptr || delegate == nullptr || !index.isValid())
			{
				return;
			}
			delegate->setModelData(editor, model(), index);
			closeEditor(editor, QAbstractItemDelegate::SubmitModelCache);
		}

	protected:
		/**
		 * 拖入的内容里是否包含受支持的模型文件（stl/ply）
		 */
		static bool hasModelFile(const QMimeData* mimeData)
		{
			if (mimeData == nullptr || !mimeData->hasUrls())
			{
				return false;
			}
			for (const QUrl& url : mimeData->urls())
			{
				if (!url.isLocalFile())
				{
					continue;
				}
				const QString suffix = QFileInfo(url.toLocalFile()).suffix().toLower();
				if (suffix == "stl" || suffix == "ply")
				{
					return true;
				}
			}
			return false;
		}

		/**
		 * 按鼠标位置计算插入点：节点中间作为其子节点，上半插到该节点之前，下半插到其后
		 */
		void updateDropTarget(const QPoint& pos)
		{
			m_dropItem = itemAt(pos);
			m_dropOnItem = false;
			m_dropAbove = false;
			m_dropParentId = 0;
			m_dropBeforeId = 0;

			if (m_dropItem == nullptr)
			{
				//空白处：追加到顶级最后
				m_dropRect = QRect();
				return;
			}

			m_dropRect = visualItemRect(m_dropItem);
			const int y = pos.y() - m_dropRect.top();
			const int h = qMax(m_dropRect.height(), 1);
			if (y > h / 4 && y < h * 3 / 4)
			{
				//落在节点中间：作为该节点的子节点
				m_dropOnItem = true;
				m_dropParentId = m_dropItem->data(0, Qt::UserRole).toInt();
			}
			else if (y <= h / 4)
			{
				//上半部分：插到该节点之前
				m_dropAbove = true;
				m_dropParentId = (m_dropItem->parent() != nullptr)
					? m_dropItem->parent()->data(0, Qt::UserRole).toInt() : 0;
				m_dropBeforeId = m_dropItem->data(0, Qt::UserRole).toInt();
			}
			else
			{
				//下半部分：插到该节点之后
				m_dropParentId = (m_dropItem->parent() != nullptr)
					? m_dropItem->parent()->data(0, Qt::UserRole).toInt() : 0;
				m_dropBeforeId = nextSiblingId(m_dropItem);
			}
		}

		void dragEnterEvent(QDragEnterEvent* event) override
		{
			if (hasModelFile(event->mimeData()))
			{
				updateDropTarget(event->position().toPoint());
				viewport()->update();
				event->acceptProposedAction();
				return;
			}
			QTreeWidget::dragEnterEvent(event);
		}

		void dragMoveEvent(QDragMoveEvent* event) override
		{
			if (hasModelFile(event->mimeData()))
			{
				updateDropTarget(event->position().toPoint());
				viewport()->update();
				event->acceptProposedAction();
				return;
			}
			QTreeWidget::dragMoveEvent(event);
		}

		void dragLeaveEvent(QDragLeaveEvent* event) override
		{
			m_dropItem = nullptr;
			m_dropRect = QRect();
			viewport()->update();
			QTreeWidget::dragLeaveEvent(event);
		}

		void paintEvent(QPaintEvent* event) override
		{
			QTreeWidget::paintEvent(event);
			if (m_dropItem == nullptr)
			{
				return;
			}

			//落点提示：作为子节点时描出整行，同级插入时画一条横线
			QPainter painter(viewport());
			painter.setPen(QPen(QColor(76, 140, 245), 2));
			const QRect& r = m_dropRect;
			if (m_dropOnItem)
			{
				painter.drawRect(r.adjusted(1, 1, -2, -2));
			}
			else
			{
				const int y = m_dropAbove ? r.top() : r.bottom();
				painter.drawLine(r.left(), y, r.right(), y);
			}
		}

		void startDrag(Qt::DropActions actions) override
		{
			//拖动前先提交正在编辑的名称，避免改名丢失
			commitPendingEdit();

			//记录真正被拖拽的节点，避免拖拽期间选中项变化导致移动了别的节点
			m_draggedId = 0;
			m_draggedItem = nullptr;
			QTreeWidgetItem* item = currentItem();
			if (item != nullptr)
			{
				m_draggedId = item->data(0, Qt::UserRole).toInt();
				m_draggedItem = item;
			}
			QTreeWidget::startDrag(actions);
		}

		void dropEvent(QDropEvent* event) override
		{
			//落点处理前同样先提交编辑
			commitPendingEdit();

			//外部模型文件：按落点位置插入分组，交给外部去加载并显示
			if (hasModelFile(event->mimeData()))
			{
				updateDropTarget(event->position().toPoint());
				const int parentId = m_dropParentId;
				const int beforeId = m_dropBeforeId;
				m_dropItem = nullptr;
				m_dropRect = QRect();
				viewport()->update();
				event->acceptProposedAction();

				if (fileDropped == nullptr)
				{
					return;
				}
				//多个文件：第一个插到落点位置，其余依次追加到同一父分组下
				bool first = true;
				for (const QUrl& url : event->mimeData()->urls())
				{
					if (!url.isLocalFile())
					{
						continue;
					}
					const QString filePath = url.toLocalFile();
					const QString suffix = QFileInfo(filePath).suffix().toLower();
					if (suffix != "stl" && suffix != "ply")
					{
						continue;
					}
					fileDropped(filePath, parentId, first ? beforeId : 0);
					first = false;
				}
				return;
			}

			QTreeWidgetItem* target = itemAt(event->position().toPoint());
			const DropIndicatorPosition pos = dropIndicatorPosition();

			//落在自身或自身后代上没有意义，直接忽略
			for (QTreeWidgetItem* p = target; p != nullptr; p = p->parent())
			{
				if (p == m_draggedItem)
				{
					event->ignore();
					return;
				}
			}

			//先算出落点对应的父分组与插入位置，再由基类完成本地移动（基类会拒绝非法落点）
			int parentId = 0;
			int beforeId = 0;
			if (pos == OnItem && target != nullptr)
			{
				//放到节点内部：作为该节点的最后一个子节点
				parentId = target->data(0, Qt::UserRole).toInt();
			}
			else if (target != nullptr)
			{
				//放到节点之间：与目标节点同级，并按上/下位置决定插入点
				parentId = (target->parent() != nullptr)
					? target->parent()->data(0, Qt::UserRole).toInt() : 0;
				beforeId = (pos == AboveItem)
					? target->data(0, Qt::UserRole).toInt() : nextSiblingId(target);
			}
			const int draggedId = m_draggedId;
			m_draggedItem = nullptr;
			m_draggedId = 0;

			QTreeWidget::dropEvent(event);
			if (!event->isAccepted() || draggedId <= 0 || itemMoved == nullptr)
			{
				return;
			}
			itemMoved(draggedId, parentId, beforeId);
		}

	private:
		/**
		 * 取同级中位于 item 之后的节点 id，没有则返回 0（表示排到同级最后）
		 */
		static int nextSiblingId(QTreeWidgetItem* item)
		{
			if (item == nullptr)
			{
				return 0;
			}
			QTreeWidgetItem* parent = item->parent();
			QTreeWidget* tree = item->treeWidget();
			QTreeWidgetItem* next = nullptr;
			if (parent != nullptr)
			{
				next = parent->child(parent->indexOfChild(item) + 1);
			}
			else if (tree != nullptr)
			{
				next = tree->topLevelItem(tree->indexOfTopLevelItem(item) + 1);
			}
			return (next != nullptr) ? next->data(0, Qt::UserRole).toInt() : 0;
		}

		QTreeWidgetItem* m_draggedItem = nullptr;	//当前拖拽的节点
		int m_draggedId = 0;						//当前拖拽分组 id

		//外部文件拖入时的落点信息（用于提示与插入）
		QTreeWidgetItem* m_dropItem = nullptr;
		QRect m_dropRect;
		bool m_dropOnItem = false;					//落点作为子节点
		bool m_dropAbove = false;					//落点在节点上半（插到之前）
		int m_dropParentId = 0;
		int m_dropBeforeId = 0;
	};

	/**
	 * 按设备 ID 解析目标设备：先在当前设备查找，找不到则沿父设备链向上查找
	 */
	LabelDeviceBase* resolveToDevice(LabelDeviceBase* from, const char* id)
	{
		if (from == nullptr || id == nullptr || id[0] == '\0')
		{
			return nullptr;
		}
		for (LabelDeviceBase* cur = from; cur != nullptr; cur = cur->GetParentDevice())
		{
			LabelDeviceBase* d = cur->GetDeviceById(id);
			if (d != nullptr)
			{
				return d;
			}
		}
		return nullptr;
	}
}

Show3DGroupProperty::Show3DGroupProperty(QWidget* parentWidget, LabelDeviceBase* pParentDevice)
	: LabelUiBase(parentWidget, pParentDevice)
{
	GroupTreeWidget* groupTree = new GroupTreeWidget(this);
	m_tree = groupTree;
	m_tree->setColumnCount(7);
	m_tree->setHeaderLabels(QStringList() << "名称" << "ID" << "显示" << "边线" << "" << "" << "");
	m_tree->setRootIsDecorated(true);
	m_tree->setAlternatingRowColors(true);
	//名称编辑只由双击触发（见 itemDoubleClicked），其余情况不允许编辑
	m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
	m_tree->setUniformRowHeights(true);
	m_tree->setIndentation(TreeIndentation);
	//自定义分支装饰：蓝色虚线连接线 + 蓝色方块加减号
	m_tree->setStyle(new TreeBranchStyle());

	//支持把分组整体拖动到其他分组下，或拖动到上一级
	m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
	m_tree->setDragEnabled(true);
	m_tree->setAcceptDrops(true);
	m_tree->setDropIndicatorShown(true);
	m_tree->setDragDropOverwriteMode(false);
	m_tree->setDragDropMode(QAbstractItemView::InternalMove);
	m_tree->setDefaultDropAction(Qt::MoveAction);
	groupTree->itemMoved = [this](int draggedId, int newParentId, int beforeId)
	{
		onItemMoved(draggedId, newParentId, beforeId);
	};
	groupTree->fileDropped = [this](const QString& filePath, int parentId, int beforeId)
	{
		onFileDropped(filePath, parentId, beforeId);
	};

	//字体在默认字号基础上放大一号，行高按默认行高的 1.5 倍设置（行间距增加 0.5 倍）
	const int baseRowHeight = m_tree->fontMetrics().height() + 4;
	QFont treeFont = m_tree->font();
	treeFont.setPointSizeF(treeFont.pointSizeF() + 1.0);
	m_tree->setFont(treeFont);
	m_rowHeight = qRound(baseRowHeight * 1.5);

	//名称列拉伸填充；ID/显示/边线列固定较窄宽度，保证深层节点的名称仍有显示空间
	m_tree->header()->setStretchLastSection(false);
	m_tree->header()->setSectionResizeMode(NameColumn, QHeaderView::Stretch);
	m_tree->header()->setSectionResizeMode(IdColumn, QHeaderView::Fixed);
	m_tree->header()->setSectionResizeMode(VisibleColumn, QHeaderView::Fixed);
	m_tree->header()->setSectionResizeMode(EdgeColumn, QHeaderView::Fixed);
	m_tree->header()->resizeSection(IdColumn, IdColumnWidth);
	m_tree->header()->resizeSection(VisibleColumn, CheckColumnWidth);
	m_tree->header()->resizeSection(EdgeColumn, CheckColumnWidth);
	m_tree->header()->setSectionResizeMode(IconColumn, QHeaderView::Fixed);
	m_tree->header()->resizeSection(IconColumn, IconColumnWidth);
	m_tree->header()->setSectionResizeMode(OpenColumn, QHeaderView::Fixed);
	m_tree->header()->resizeSection(OpenColumn, OpenColumnWidth);
	m_tree->header()->setSectionResizeMode(DeleteColumn, QHeaderView::Fixed);
	m_tree->header()->resizeSection(DeleteColumn, DeleteColumnWidth);

	connect(m_tree, &QTreeWidget::itemChanged, this, &Show3DGroupProperty::onItemChanged);
	connect(m_tree, &QTreeWidget::itemClicked, this, &Show3DGroupProperty::onItemClicked);
	connect(m_tree, &QTreeWidget::itemDoubleClicked, this, &Show3DGroupProperty::onItemDoubleClicked);
}

Show3DGroupProperty::~Show3DGroupProperty()
{
	//m_tree 以 this 为父对象，由 QWidget 父子机制统一销毁
	m_tree = nullptr;
}

bool Show3DGroupProperty::DeviceInit(OssJson& initJson)
{
	return LabelUiBase::DeviceInit(initJson);
}

bool Show3DGroupProperty::DeviceDeinit()
{
	return LabelUiBase::DeviceDeinit();
}

bool Show3DGroupProperty::DeviceStart()
{
	if (!LabelUiBase::DeviceStart())
	{
		return false;
	}

	const char* pcTo = m_property["to"].asCString();
	m_toDevice = resolveToDevice(this, pcTo);
	if (m_toDevice == nullptr)
	{
		WriteLog("show3DGroupProperty toDevice is nullptr:%s\n", pcTo != nullptr ? pcTo : "");
	}

	//默认工程：cfg 的 defaultProject 指向一个工程 json，启动时加载并让 show3D 显示
	loadDefaultProjectOnce();

	//延迟到事件循环启动后再拉取初始数据，确保 show3D 已完成 DeviceInit/DeviceStart
	QTimer::singleShot(0, this, [this]() { requestRefresh(); });
	return true;
}

void Show3DGroupProperty::loadDefaultProjectOnce()
{
	if (m_defaultProjectLoaded)
	{
		return;
	}
	const char* pcProject = m_property["defaultProject"].asCString();
	if (pcProject == nullptr || pcProject[0] == '\0')
	{
		return;
	}

	m_defaultProjectLoaded = true;
	const QString projectPath = QString::fromUtf8(pcProject);
	//延迟到事件循环启动后执行，确保 show3D 已完成 DeviceInit
	QTimer::singleShot(0, this, [this, projectPath]() { loadProjectFile(projectPath); });
}

void Show3DGroupProperty::resizeEvent(QResizeEvent* event)
{
	LabelUiBase::resizeEvent(event);
	if (m_tree != nullptr)
	{
		m_tree->move(0, 0);
		m_tree->resize(width(), height());
	}

	//首次获得有效尺寸后补拉一次数据，避免依赖 DeviceStart 的启动时序
	if (!m_initialPulled && m_tree != nullptr && width() > 0 && height() > 0)
	{
		m_initialPulled = true;
		//DeviceStart 未被调用时，在这里补加载默认工程
		loadDefaultProjectOnce();
		requestRefresh();
	}
}

int Show3DGroupProperty::OnRefreshGroups(WParam wparam, LParam lparam)
{
	//WParam 为分组信息 OssJson 对象地址，无需再解析字符串
	OssJson* root = static_cast<OssJson*>(wparam);
	if (root == nullptr || m_tree == nullptr)
	{
		return MSG_PARAM_ERROR;
	}
	buildTree((*root)["groups"]);
	return MSG_OK;
}

void Show3DGroupProperty::requestRefresh()
{
	//DeviceStart 时目标设备可能尚未就绪，再解析一次
	if (m_toDevice == nullptr)
	{
		const char* pcTo = m_property["to"].asCString();
		m_toDevice = resolveToDevice(this, pcTo);
	}
	if (m_toDevice == nullptr || m_tree == nullptr)
	{
		return;
	}

	m_refreshRetry = 0;
	refreshFromDevice();
}

void Show3DGroupProperty::refreshFromDevice()
{
	if (m_toDevice == nullptr || m_tree == nullptr)
	{
		return;
	}

	OssJson out;
	m_toDevice->SendCommand("getProject", (WParam)&out, 0);

	const OssJson& groups = out["groups"];
	const int count = (groups.ValueType() == JSON_ARRAY_VAL) ? groups.Size() : 0;
	buildTree(groups);

	//目标设备启动阶段可能还没有分组数据，稍后重试
	if (count == 0 && m_refreshRetry < 5)
	{
		++m_refreshRetry;
		QTimer::singleShot(200, this, [this]() { refreshFromDevice(); });
	}
}

void Show3DGroupProperty::buildTree(const OssJson& groups)
{
	if (m_tree == nullptr)
	{
		return;
	}

	//重建会删除全部节点：先把正在编辑的名称提交掉，否则改名会被丢弃
	static_cast<GroupTreeWidget*>(m_tree)->commitPendingEdit();

	m_suppressItemChanged = true;
	m_tree->clear();

	//唯一的根节点，所有分组挂在其下，形成完整树形结构
	QTreeWidgetItem* root = new QTreeWidgetItem(m_tree);
	root->setText(NameColumn, "全部分组");
	//根节点不可拖动，但可作为放置目标（拖到根节点即移动到顶级）
	root->setFlags(Qt::ItemIsEnabled | Qt::ItemIsDropEnabled);
	root->setSizeHint(0, QSize(0, m_rowHeight));
	//根节点行末的保存图标：把当前组信息导出为 json 文件
	root->setIcon(IconColumn, style()->standardIcon(QStyle::SP_DialogSaveButton));
	root->setToolTip(IconColumn, "保存分组信息到 json 文件");
	//保存图标旁边的打开图标：读取之前保存的工程文件并显示到 show3D
	root->setIcon(OpenColumn, style()->standardIcon(QStyle::SP_DialogOpenButton));
	root->setToolTip(OpenColumn, "打开工程文件（json）");

	if (groups.ValueType() == JSON_ARRAY_VAL)
	{
		const int n = groups.Size();
		for (int i = 0; i < n; ++i)
		{
			QTreeWidgetItem* item = buildNode(groups[i]);
			if (item != nullptr)
			{
				root->addChild(item);
			}
		}
	}
	m_tree->expandToDepth(3);
	m_suppressItemChanged = false;
}

QTreeWidgetItem* Show3DGroupProperty::buildNode(const OssJson& group)
{
	if (group.ValueType() != JSON_OBJ_VAL)
	{
		return nullptr;
	}

	QTreeWidgetItem* item = new QTreeWidgetItem();
	const int id = group["id"].asInt();
	item->setData(NameColumn, Qt::UserRole, id);
	item->setSizeHint(0, QSize(0, m_rowHeight));

	//名称可编辑，为空时退回默认名；ID 只读显示
	const char* name = group["name"].asCString();
	const QString nameText = (name != nullptr && name[0] != '\0')
		? QString::fromUtf8(name) : QString("组 %1").arg(id);
	item->setText(NameColumn, nameText);
	item->setText(IdColumn, QString::number(id));
	item->setTextAlignment(IdColumn, Qt::AlignRight | Qt::AlignVCenter);

	item->setFlags(item->flags() | Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsEditable);
	item->setCheckState(VisibleColumn, group["visible"].asBool() ? Qt::Checked : Qt::Unchecked);
	item->setCheckState(EdgeColumn, group["showEdge"].asBool() ? Qt::Checked : Qt::Unchecked);

	//行末删除图标：点击后删除该分组及其所有子分组，show3D 同步移除对应模型
	item->setIcon(DeleteColumn, style()->standardIcon(QStyle::SP_TrashIcon));
	item->setToolTip(DeleteColumn, "删除该分组及其子分组");

	//分组来源文件：记录路径（不显示文本），并给出可点击的图标
	const char* path = group["path"].asCString();
	if (path != nullptr && path[0] != '\0')
	{
		item->setData(NameColumn, PathRole, QString::fromUtf8(path));
		item->setIcon(IconColumn, style()->standardIcon(QStyle::SP_FileIcon));
		item->setToolTip(IconColumn, "点击查看来源文件路径");
	}

	const OssJson& children = group["children"];
	if (children.ValueType() == JSON_ARRAY_VAL)
	{
		const int n = children.Size();
		for (int i = 0; i < n; ++i)
		{
			QTreeWidgetItem* child = buildNode(children[i]);
			if (child != nullptr)
			{
				item->addChild(child);
			}
		}
	}
	return item;
}

void Show3DGroupProperty::collectSubtreeIds(QTreeWidgetItem* item, std::vector<int>& ids) const
{
	if (item == nullptr)
	{
		return;
	}
	const int id = item->data(0, Qt::UserRole).toInt();
	if (id > 0)
	{
		ids.push_back(id);
	}
	for (int i = 0; i < item->childCount(); ++i)
	{
		collectSubtreeIds(item->child(i), ids);
	}
}

void Show3DGroupProperty::onItemChanged(QTreeWidgetItem* item, int column)
{
	if (m_suppressItemChanged || item == nullptr || m_toDevice == nullptr)
	{
		return;
	}

	//名称编辑：把新名称发给 show3D（为空时退回默认名）
	if (column == NameColumn)
	{
		const int id = item->data(NameColumn, Qt::UserRole).toInt();
		if (id <= 0)
		{
			return;
		}
		QString name = item->text(NameColumn).trimmed();
		if (name.isEmpty())
		{
			name = QString("组 %1").arg(id);
			m_suppressItemChanged = true;
			item->setText(NameColumn, name);
			m_suppressItemChanged = false;
		}

		//延后到编辑提交完成后再发消息：设备回推会重建树，
		//不能在编辑器提交过程中删除当前节点，否则名称可能被回滚
		QTimer::singleShot(0, this, [this, id, name]()
		{
			if (m_toDevice == nullptr)
			{
				return;
			}
			OssJson op;
			op["id"] = static_cast<long>(id);
			QByteArray nameUtf8 = name.toUtf8();
			op["name"] = nameUtf8.constData();
			//key 为动作名称，value 为该动作的参数
			OssJson req;
			req["set"].Push(op);
			m_toDevice->SendCommand("setProject", (WParam)&req, 0);
			//以 show3D 中保存的分组信息为准重建一次树
			requestRefresh();
		});
		return;
	}

	if (column != VisibleColumn && column != EdgeColumn)
	{
		return;
	}

	const bool checked = (item->checkState(column) == Qt::Checked);
	std::vector<int> ids;
	collectSubtreeIds(item, ids);
	if (ids.empty())
	{
		return;
	}

	//同样延后发送，避免在复选框变化过程中直接重建树
	const bool setVisible = (column == VisibleColumn);
	QTimer::singleShot(0, this, [this, ids, setVisible, checked]()
	{
		if (setVisible)
		{
			sendBatchSet(ids, true, checked, false, false);
		}
		else
		{
			sendBatchSet(ids, false, false, true, checked);
		}
	});
}

void Show3DGroupProperty::onItemDoubleClicked(QTreeWidgetItem* item, int column)
{
	//双击名称进入编辑状态；根节点与 ID 列不可编辑
	if (item == nullptr || column != NameColumn || m_tree == nullptr)
	{
		return;
	}
	if (item->data(NameColumn, Qt::UserRole).toInt() <= 0)
	{
		return;
	}
	m_tree->editItem(item, NameColumn);
}

void Show3DGroupProperty::onItemClicked(QTreeWidgetItem* item, int column)
{
	if (item == nullptr || m_tree == nullptr)
	{
		return;
	}

	const bool isRoot = (item->data(NameColumn, Qt::UserRole).toInt() <= 0);
	//根节点的打开图标：读取之前保存的工程文件并交给 show3D 显示
	if (isRoot && column == OpenColumn)
	{
		openProjectFile();
		return;
	}
	//删除图标：删除该分组及其子分组（show3D 同步移除对应模型）
	if (!isRoot && column == DeleteColumn)
	{
		deleteGroup(item);
		return;
	}
	if (column != IconColumn)
	{
		return;
	}

	//根节点的保存图标：把当前分组信息导出为 json 文件
	if (isRoot)
	{
		saveGroupsToFile();
		return;
	}

	const QString path = item->data(NameColumn, PathRole).toString();
	if (path.isEmpty())
	{
		return;
	}

	//鼠标点击图标后，在光标位置向上浮出路径气泡
	QToolTip::showText(QCursor::pos(), path, m_tree);
}

void Show3DGroupProperty::deleteGroup(QTreeWidgetItem* item)
{
	if (item == nullptr || m_toDevice == nullptr)
	{
		return;
	}
	const int id = item->data(NameColumn, Qt::UserRole).toInt();
	if (id <= 0)
	{
		return;
	}

	//只传被点击分组的 id：show3D 的 removeGroup 会连同其全部子分组一并移除，
	//并从模型数据哈希中删除对应项、重传重绘，3D 场景中的模型随之消失
	OssJson op;
	op["id"] = static_cast<long>(id);
	OssJson req;
	req["remove"].Push(op);
	m_toDevice->SendCommand("setProject", (WParam)&req, 0);

	//删除完成后按设备数据重建一次，保证树与 show3D 一致
	QTimer::singleShot(0, this, [this]() { requestRefresh(); });
}

void Show3DGroupProperty::saveGroupsToFile()
{
	if (m_toDevice == nullptr)
	{
		return;
	}

	const QString path = QFileDialog::getSaveFileName(this, "保存分组信息", "project.json"
		, "JSON 文件 (*.json);;所有文件 (*)");
	if (path.isEmpty())
	{
		return;
	}

	//向设备取一次最新的分组信息（含层级、名称、路径等）
	OssJson out;
	m_toDevice->SendCommand("getProject", (WParam)&out, 0);

	std::vector<char> buf(static_cast<size_t>(SaveJsonBufSize), 0);
	const int len = out.ToJsonString(buf.data(), static_cast<int>(buf.size()));
	if (len <= 0)
	{
		WriteLog("show3DGroupProperty save groups failed: json buffer is too small\n");
		return;
	}

	QString filePath = path;
	if (!filePath.endsWith(".json", Qt::CaseInsensitive))
	{
		filePath += ".json";
	}

	QFile file(filePath);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
	{
		WriteLog("show3DGroupProperty save groups failed:%s\n", filePath.toUtf8().constData());
		return;
	}
	file.write(buf.data(), len);
	file.close();
}

void Show3DGroupProperty::openProjectFile()
{
	if (m_toDevice == nullptr)
	{
		return;
	}

	const QString path = QFileDialog::getOpenFileName(this, "打开工程文件", QString()
		, "JSON 工程文件 (*.json);;所有文件 (*)");
	if (path.isEmpty())
	{
		return;
	}
	loadProjectFile(path);
}

bool Show3DGroupProperty::loadProjectFile(const QString& path)
{
	if (m_toDevice == nullptr || path.isEmpty())
	{
		return false;
	}

	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
	{
		WriteLog("show3DGroupProperty open project failed:%s\n", path.toUtf8().constData());
		return false;
	}
	const QByteArray content = file.readAll();
	file.close();

	//解析工程 json，直接以 OssJson 对象地址发给 show3D，由它按内容加载模型并显示
	OssJson project;
	if (project.ParseJson(content.constData()) != 0)
	{
		WriteLog("show3DGroupProperty open project parse failed:%s\n", path.toUtf8().constData());
		return false;
	}
	m_toDevice->SendCommand("showProject", (WParam)&project, 0);

	//按打开后的分组数据重建一次树
	QTimer::singleShot(0, this, [this]() { requestRefresh(); });
	return true;
}

void Show3DGroupProperty::onItemMoved(int draggedId, int newParentId, int beforeId)
{
	if (m_toDevice == nullptr || draggedId <= 0 || draggedId == newParentId)
	{
		return;
	}

	//把新的父分组与同级插入位置通知给 show3D：整个子树随之移动；
	//成环的移动会被设备拒绝
	//key 为动作名称，value 为该动作的参数
	OssJson op;
	op["id"] = static_cast<long>(draggedId);
	op["parentId"] = static_cast<long>(newParentId);
	op["beforeId"] = static_cast<long>(beforeId);
	OssJson req;
	req["set"].Push(op);

	m_toDevice->SendCommand("setProject", (WParam)&req, 0);

	//拖拽结束后按设备数据重建一次，保证被拒绝的移动（如成环）能回退
	QTimer::singleShot(0, this, [this]() { requestRefresh(); });
}

void Show3DGroupProperty::onFileDropped(const QString& filePath, int parentId, int beforeId)
{
	if (m_toDevice == nullptr || filePath.isEmpty())
	{
		return;
	}

	//把文件路径（WParam）与插入位置（LParam 的 OssJson）发给 show3D，
	//由其加载为新的分组并按 parentId/beforeId 放置；clearAllModel 缺省为 false
	QByteArray pathUtf8 = filePath.toUtf8();
	OssJson lparam;
	lparam["parentId"] = static_cast<long>(parentId);
	lparam["beforeId"] = static_cast<long>(beforeId);

	m_toDevice->SendCommand("showModelByFilePath", (WParam)pathUtf8.constData(), (LParam)&lparam);

	//加载完成后按设备数据重建一次，保证新分组出现在落点位置
	QTimer::singleShot(0, this, [this]() { requestRefresh(); });
}

void Show3DGroupProperty::sendBatchSet(const std::vector<int>& ids, bool setVisible, bool visible
	, bool setEdge, bool edge)
{
	if (m_toDevice == nullptr || ids.empty())
	{
		return;
	}

	//key 为动作名称，value 为该动作的参数：一次消息提交多个分组的设置
	OssJson req;
	OssJson& setArr = req["set"];
	for (int id : ids)
	{
		OssJson op;
		op["id"] = static_cast<long>(id);
		if (setVisible)
		{
			op["visible"] = visible;
		}
		if (setEdge)
		{
			op["showEdge"] = edge;
		}
		setArr.Push(op);
	}
	m_toDevice->SendCommand("setProject", (WParam)&req, 0);
	requestRefresh();
}

static OssVersion g_version = {
	"V5.0.0.0",
	"show3DGroupProperty",
	"wjh",
	__DATE__ " " __TIME__,
	"create show3d group property tree ui driver. Ai 2026.12.12\n"
	"\n\n"
};

LABEL_UI_ENTRY(Show3DGroupProperty)
