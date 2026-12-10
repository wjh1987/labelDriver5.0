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
#include <vector>
#include <algorithmBase/triangle.h>
#include <algorithmBase/lineSegment.h>
#include <algorithmBase/point3d.h>
#include "meshlabTrackball.h"

class LabelUiBase;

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
	 * 加载 STL 模型
	 */
	bool loadModel(const QString& filePath, QString* errMsg = nullptr);

	/**
	 * 追加加载 PLY 线段与点（可多次调用）
	 */
	bool appendSegments(const QString& filePath, QString* errMsg = nullptr);

	/**
	 * 清空所有数据
	 */
	void clearAll();

	/**
	 * 获取当前显示的所有几何数据(三角面、线段、点)
	 */
	void getModel(std::vector<ld::Triangle3D>& triangles
		, std::vector<ld::LineSegment>& segments
		, std::vector<ld::Point3D>& points) const;

	/**
	 * 直接显示内存中的几何数据(三角面、线段、点)，不经过文件
	 */
	bool setModel(const std::vector<ld::Triangle3D>& triangles
		, const std::vector<ld::LineSegment>& segments
		, const std::vector<ld::Point3D>& points);

	/**
	 * 设置是否显示三角面模型的边线（不影响单独加载的线段）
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
	 * 设置是否显示鼠标单击选中的点/面片信息
	 */
	void setShowInfo(bool show);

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

	// 几何数据
	std::vector<ld::Triangle3D> m_triangles;
	std::vector<ld::LineSegment> m_segments;
	std::vector<ld::Point3D> m_points;

	QVector3D m_bboxMin;
	QVector3D m_bboxMax;
	bool m_hasBbox = false;
	bool m_needUpload = false;
	bool m_showModelEdges = false;
	bool m_showInfo = false;
	SelectionInfo m_selection;

	// OpenGL 资源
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
	 * 加载 STL 模型
	 */
	bool loadModel(const QString& filePath, QString* errMsg = nullptr);

	/**
	 * 追加加载 PLY 线段与点（可多次调用）
	 */
	bool appendSegments(const QString& filePath, QString* errMsg = nullptr);

	/**
	 * 清空所有数据
	 */
	void clearAll();

	/**
	 * 获取当前显示的所有几何数据(三角面、线段、点)
	 */
	bool getModel(std::vector<ld::Triangle3D>& triangles
		, std::vector<ld::LineSegment>& segments
		, std::vector<ld::Point3D>& points) const;

	/**
	 * 直接显示内存中的几何数据(三角面、线段、点)，不经过文件
	 */
	bool setModel(const std::vector<ld::Triangle3D>& triangles
		, const std::vector<ld::LineSegment>& segments
		, const std::vector<ld::Point3D>& points);

	/**
	 * 设置是否显示三角面模型的边线
	 */
	void setShowModelEdges(bool show);

	/**
	 * 设置是否显示鼠标单击选中的点/面片信息
	 */
	void setShowInfo(bool show);

	/**
	 * 恢复到初始视角
	 */
	void resetView();

protected:
	void resizeEvent(QResizeEvent* event) override;

private:
	//内部 GL 窗口（生命周期由容器接管）
	Model3DView* m_view = nullptr;
	//承载 GL 窗口的 QWidget 容器
	QWidget* m_container = nullptr;
};
