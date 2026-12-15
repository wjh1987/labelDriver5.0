#pragma once

#include <QWidget>
#include <QOpenGLWindow>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLBuffer>
#include <QVector3D>
#include <QQuaternion>
#include <QPoint>
#include <QHash>
#include <vector>
#include <memory>
#include <json/ossJson.h>
#include <algorithmBase/triangle.h>
#include <algorithmBase/lineSegment.h>
#include <algorithmBase/point3d.h>
#include <algorithmBase/model.h>
#include "meshlabTrackball.h"

class LabelUiBase;
class QMimeData;
class QDragEnterEvent;
class QDropEvent;

/**
 * 几何分组：每次加载的文件/数据对应一个组，组与组之间追加显示、互不覆盖。
 * 拾取信息(showInfo)为全局设置，对所有组生效；visible/showEdge 为组级属性。
 */
struct ModelGroup
{
	int id = 0;					//自动生成的唯一标识
	QString name;				//分组名称（可编辑，默认"组 N"）
	bool visible = true;		//显示/隐藏
	bool showEdge = false;		//显示该组模型的边线（仅对三角面生效）
	QString path;				//来源文件路径（用于工程保存与重新加载）
	JH::Model model;
};

/**
 * 3D 显示窗口：显示三角面模型、线段与点
 * 左键拖动旋转（轨迹球），中键拖动平移，滚轮缩放
 *
 * 使用 QOpenGLWindow 而不是 QOpenGLWidget：QOpenGLWidget 会让宿主窗口
 * 强制走 RHI(GL) 的 backing store 合成路径，Qt 6.9 下程序退出时会在
 * QBackingStoreRhiSupport 销毁阶段访问违例。QOpenGLWindow 有独立上下文，
 * 不参与宿主窗口的合成。
 */
class Model3DView : public QOpenGLWindow, protected QOpenGLFunctions
{
	Q_OBJECT

public:
	/**
	 *@ownerUi    所属 UI 驱动（保留 LabelUiBase 类型），用于双击选中后上报数据
	 */
	explicit Model3DView(LabelUiBase* ownerUi, QOpenGLWindow* parent = nullptr);
	~Model3DView() override;

	/**
	 * 加载拖拽进入窗口的文件：stl 作为三角面模型，ply 作为线段与点，
	 * 每个文件追加为一个新组，不覆盖已有模型。
	 */
	void loadDroppedFiles(const QMimeData* mimeData);

	/**
	 * 加载 STL 模型，追加为一个新组（不覆盖已有模型）
	 *@parentId     父分组 ID，0 表示顶级
	 *@outGroupId   非 nullptr 时输出新分组 ID
	 */
	bool loadStlModel(const QString& filePath, QString* errMsg = nullptr
		, int parentId = 0, int* outGroupId = nullptr);

	/**
	 * 追加加载 PLY 线段与点为一个新组（可多次调用）
	 *@parentId     父分组 ID，0 表示顶级
	 *@outGroupId   非 nullptr 时输出新分组 ID
	 */
	bool loadPlyModel(const QString& filePath, QString* errMsg = nullptr
		, int parentId = 0, int* outGroupId = nullptr);

	/**
	 * 清空所有分组
	 */
	void clearAll();

	/**
	 * 获取当前显示(可见分组)的所有几何数据(三角面、线段、点)
	 */
	void getModel(OUT JH::Model& model) const;

	/**
	 * 直接显示内存中的几何数据(三角面、线段、点)，追加为一个新组（不覆盖已有模型）
	 *@parentId     父分组 ID，0 表示顶级
	 *@outGroupId   非 nullptr 时输出新分组 ID
	 */
	bool setModel(const JH::Model& model
		, int parentId = 0, int* outGroupId = nullptr);

	/**
	 * 设置是否显示三角面模型的边线：同时设置所有分组与后续新建分组的默认值
	 */
	void setShowModelEdges(bool show);

	/**
	 * 选中信息
	 */
	struct SelectionInfo
	{
		bool valid = false;
		bool isPoint = false;
		QVector3D point;	//选中的点
		QVector3D tri[3];	//选中面片的三个顶点
	};

	/**
	 * 设置是否显示鼠标单击选中的点/面片信息（全局设置，对所有分组生效）
	 */
	void setShowInfo(bool show);

	/**
	 * 设置指定分组的属性
	 *@id          分组ID
	 *@visible     非 nullptr 时修改显示/隐藏；nullptr 表示不修改
	 *@showEdge    非 nullptr 时修改该组边线显示；nullptr 表示不修改
	 *@parentId    非 nullptr 时修改父分组（0 表示设为顶级）；nullptr 表示不修改，
	 *             不允许把分组挂到自身或其后代下（会形成环）
	 *@name        非 nullptr 时修改分组名称；nullptr 表示不修改
	 *@return      找到该分组并应用返回 true，否则返回 false
	 */
	bool setGroupAttribute(int id, const bool* visible, const bool* showEdge
		, const int* parentId = nullptr, const QString* name = nullptr);

	/**
	 * 移动分组：修改父分组并按同级顺序插入（整个子树随之移动）
	 *@id          被移动的分组ID
	 *@parentId    新的父分组ID（0 表示顶级；小于 0 表示保持原父分组不变）
	 *@beforeId    插入到该同级分组之前（0 表示排到该级的最后）
	 *@return      移动成功返回 true；分组不存在、父分组非法或成环时返回 false
	 */
	bool moveGroup(int id, int parentId, int beforeId = 0);

	/**
	 * 移除分组：连同其全部子分组一起删除
	 *@return 找到该分组并移除返回 true
	 */
	bool removeGroup(int id);

	/**
	 * 获取全部分组信息，按层级写入 out：
	 *   out["groups"] = [
	 *     { "id":int, "visible":bool, "showEdge":bool, "path":string, "children":[ <同结构递归> ] },
	 *     ...
	 *   ]
	 * parentId 为 0 的分组作为顶级节点，其余按父子关系嵌套。
	 * path 为该分组来源文件路径，无文件来源时为空字符串。
	 */
	void getProjectInfo(OssJson& out) const;

	/**
	 * 把所有分组按组名称保存到指定目录：
	 * 三角面存为 <组名>.stl，线段/点存为 <组名>.ply
	 *@return 成功导出的文件数量
	 */
	int saveAllGroups(const QString& dir, QString* errMsg = nullptr) const;

Q_SIGNALS:
	/**
	 * 分组信息发生变化（新增/删除/属性改变）时发出，在 UI 线程触发
	 */
	void groupsChanged();

protected:
	void initializeGL() override;
	void resizeGL(int w, int h) override;
	void paintGL() override;

	void mousePressEvent(QMouseEvent* event) override;
	void mouseMoveEvent(QMouseEvent* event) override;
	void mouseReleaseEvent(QMouseEvent* event) override;
	void mouseDoubleClickEvent(QMouseEvent* event) override;
	void wheelEvent(QWheelEvent* event) override;

	/**
	 * 恢复到初始视角
	 */
	void resetView();

private:
	/**
	 * 追加一个分组，返回新分组的 ID（失败返回 0）
	 *@parentId     父分组 ID，0 表示顶级；指向不存在的分组时按顶级处理
	 *@outGroupId   非 nullptr 时输出新分组 ID
	 *@path         来源文件路径（随分组信息上报，不参与渲染），可为空
	 */
	int addGroup(const JH::Model& model, bool showEdge
		, int parentId = 0, int* outGroupId = nullptr
		, const QString& path = QString());

	/**
	 * 按 id 从哈希映射查找分组（UI 线程）
	 */
	ModelGroup* findGroup(int id);
	const ModelGroup* findGroup(int id) const;

	/**
	 * 判断把 id 的父分组设为 newParentId 是否会形成环（含自父）
	 */
	bool wouldCreateCycle(int id, int newParentId) const;

	/**
	 * 按 JSON 层级树的顺序补全各节点属性并写入 arr
	 */
	void writeGroupNode(OssJson& arr, const OssJson& nodes) const;

	void uploadAll();
	void updateBoundingBox();
	bool pickModelPoint(const QPoint& pos, QVector3D& point, SelectionInfo* selection = nullptr) const;

	/**
	 * 在上下文仍然有效时释放 GL 资源（幂等）
	 */
	void releaseGLResources();

	/**
	 * 通过所属 UI 驱动的 DeviceReport 上报选中点/面片的坐标信息
	 */
	void reportSelection(const SelectionInfo& selection);

	//所属 UI 驱动（保留 LabelUiBase 类型）
	LabelUiBase* m_ownerUi = nullptr;

	// ID 到模型分组的哈希映射；层级关系独立保存在 m_groupTree 中
	QHash<int, ModelGroup> m_groups;
	//纯 ID 层级树：根为数组，节点格式 { "id":int, "children":[...] }
	OssJson m_groupTree;
	int m_nextGroupId = 1;	//下一个自动生成的分组 ID
	bool m_defaultShowEdge = false;	//新建分组的默认边线显示状态

	// 每次上传时记录的各可见分组在全局 VBO 中的绘制范围（与可见分组顺序一致）
	struct GroupDrawRange
	{
		int triOffset = 0;
		int triCount = 0;
		int lineOffset = 0;
		int lineCount = 0;
		int pointOffset = 0;
		int pointCount = 0;
		bool showEdge = false;
	};
	std::vector<GroupDrawRange> m_drawRanges;

	QVector3D m_bboxMin;
	QVector3D m_bboxMax;
	bool m_hasBbox = false;
	bool m_needUpload = false;
	bool m_showInfo = false;
	SelectionInfo m_selection;

	// OpenGL 资源（全局聚合，按可见分组的绘制范围分 drawArrays 调用）
	QOpenGLShaderProgram m_modelProgram;
	QOpenGLShaderProgram m_simpleProgram;
	QOpenGLVertexArrayObject m_modelVao;
	QOpenGLVertexArrayObject m_lineVao;
	QOpenGLVertexArrayObject m_pointVao;
	QOpenGLBuffer m_modelPosVbo;
	QOpenGLBuffer m_modelNormalVbo;
	QOpenGLBuffer m_lineVbo;
	QOpenGLBuffer m_pointVbo;
	//选中高亮（面片边线/点）
	QOpenGLVertexArrayObject m_highlightVao;
	QOpenGLBuffer m_highlightVbo;
	bool m_glReady = false;
	//GL 资源是否已释放，保证 releaseGLResources 幂等
	bool m_glResReleased = false;

	/**
	 * 上下文自带的函数对象。
	 * 不使用 QOpenGLFunctions_3_3_Core 继承：它会持有上下文后端的引用计数，
	 * 当上下文先于控件销毁时，该基类析构会触发 Qt 断言。
	 */
	QOpenGLFunctions* m_funcs = nullptr;

	/**
	 * 桌面版独有的 glPolygonMode，由上下文手动取地址（QOpenGLFunctions 不提供）
	 */
	void (*m_polygonMode)(GLenum face, GLenum mode) = nullptr;

	// MeshLab 轨迹球：相机固定，鼠标操作改变模型变换
	MeshLabTrackball m_trackball;

	// 坐标轴资源
	QOpenGLVertexArrayObject m_axisVao;
	QOpenGLBuffer m_axisVbo;

	//外部容器需要转发 resetView
	friend class Model3DWidget;
};

/**
 * 对外的 3D 控件：QWidget 容器 + 内部 QOpenGLWindow，
 * 使宿主窗口（Show3DUi）不再直接使用 QOpenGLWidget。
 */
class Model3DWidget : public QWidget
{
	Q_OBJECT

public:
	explicit Model3DWidget(LabelUiBase* ownerUi, QWidget* parent = nullptr);
	~Model3DWidget() override;

	/**
	 * 加载 STL 模型，追加为一个新组
	 */
	bool loadStlModel(const QString& filePath, QString* errMsg = nullptr
		, int parentId = 0, int* outGroupId = nullptr);

	/**
	 * 追加加载 PLY 线段与点为一个新组
	 */
	bool loadPlyModel(const QString& filePath, QString* errMsg = nullptr
		, int parentId = 0, int* outGroupId = nullptr);

	/**
	 * 设置是否允许把文件拖到视图上显示（对应 cfg 的 drag 属性）
	 * 为 false 时完全忽略拖拽，避免无限制的拖动
	 */
	void setDragEnabled(bool enabled);

	/**
	 * 把所有分组按组名称保存到指定目录：
	 * 三角面存为 <组名>.stl，线段/点存为 <组名>.ply
	 *@return 成功导出的文件数量
	 */
	int saveAllGroups(const QString& dir, QString* errMsg = nullptr) const;

	/**
	 * 清空所有分组
	 */
	void clearAll();

	/**
	 * 获取当前显示(可见分组)的所有几何数据(三角面、线段、点)
	 */
	bool getModel(OUT JH::Model& model) const;

	/**
	 * 直接显示内存中的几何数据(三角面、线段、点)，追加为一个新组
	 */
	bool setModel(const JH::Model& model
		, int parentId = 0, int* outGroupId = nullptr);

	/**
	 * 设置所有分组的边线显示（以及后续新建分组的默认值）
	 */
	void setShowModelEdges(bool show);

	/**
	 * 设置是否显示鼠标单击选中的点/面片信息（全局）
	 */
	void setShowInfo(bool show);

	/**
	 * 恢复到初始视角
	 */
	void resetView();

	/**
	 * 设置指定分组的属性（visible/showEdge/parentId/name 为 nullptr 表示不修改）
	 */
	bool setGroupAttribute(int id, const bool* visible, const bool* showEdge
		, const int* parentId = nullptr, const QString* name = nullptr);

	/**
	 * 移动分组：修改父分组并按同级顺序插入（整个子树随之移动）
	 */
	bool moveGroup(int id, int parentId, int beforeId = 0);

	/**
	 * 移除分组：连同其全部子分组一起删除
	 */
	bool removeGroup(int id);

	/**
	 * 获取全部分组信息，按层级写入 out["groups"]（含 children 嵌套）
	 */
	void getProjectInfo(OssJson& out) const;

Q_SIGNALS:
	/**
	 * 分组信息发生变化时发出（转发内部 3D 窗口的信号）
	 */
	void groupsChanged();

protected:
	void resizeEvent(QResizeEvent* event) override;

	/**
	 * 拖动文件到控件(仅接收 stl/ply)，转发给内部 3D 窗口
	 */
	void dragEnterEvent(QDragEnterEvent* event) override;
	void dropEvent(QDropEvent* event) override;

	/**
	 * 过滤内部 GL 容器上的拖拽事件
	 */
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	//内部 GL 窗口（生命周期由容器接管）
	Model3DView* m_view = nullptr;
	//承载 GL 窗口的 QWidget 容器
	QWidget* m_container = nullptr;
	//是否允许拖拽文件到视图显示（cfg 的 drag 属性，默认关闭）
	bool m_dragEnabled = false;
};
