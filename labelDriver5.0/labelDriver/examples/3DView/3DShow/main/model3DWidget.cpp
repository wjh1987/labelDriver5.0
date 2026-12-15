#include "model3DWidget.h"
#include "labelUiBase.hpp"
#include <algorithmBase/stlFile.h>
#include <algorithmBase/plyFile.h>

#include <QMouseEvent>
#include <QWheelEvent>
#include <QResizeEvent>
#include <QSurfaceFormat>
#include <QMatrix4x4>
#include <QPainter>
#include <QPainterPath>
#include <QFontMetricsF>
#include <QFont>
#include <QThread>
#include <QOpenGLContext>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QFileInfo>
#include <QDir>
#include <QRegularExpression>
#include <QStringList>
#include <QtMath>
#include <cstdio>

namespace
{
	const char* kModelVertexShader = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
uniform mat4 uMVP;
uniform mat4 uModel;
out vec3 vNormal;
void main()
{
	vNormal = mat3(uModel) * aNormal;
	gl_Position = uMVP * vec4(aPos, 1.0);
}
)";

	const char* kModelFragmentShader = R"(
#version 330 core
in vec3 vNormal;
out vec4 FragColor;
uniform vec3 uColor;
void main()
{
	vec3 n = normalize(vNormal);
	vec3 baseColor = uColor;

	//双面光照：背面翻转法线并调暗，正反面清晰区分，不会有穿透感
	if (!gl_FrontFacing)
	{
		n = -n;
		baseColor *= 0.65;
	}

	vec3 l1 = normalize(vec3(0.45, 0.75, 0.55));
	vec3 l2 = normalize(vec3(-0.60, -0.35, 0.50));
	float d1 = max(dot(n, l1), 0.0);
	float d2 = max(dot(n, l2), 0.0);
	vec3 color = baseColor * (0.30 + 0.70 * d1 + 0.25 * d2);
	FragColor = vec4(color, 1.0);
}
)";

	const char* kSimpleVertexShader = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
uniform mat4 uMVP;
uniform float uPointSize;
void main()
{
	gl_Position = uMVP * vec4(aPos, 1.0);
	gl_PointSize = uPointSize;
}
)";

	const char* kSimpleFragmentShader = R"(
#version 330 core
out vec4 FragColor;
uniform vec4 uColor;
uniform float uRoundPoint;
void main()
{
	//圆点：裁剪点精灵的四角
	if (uRoundPoint > 0.5)
	{
		vec2 d = gl_PointCoord - vec2(0.5);
		if (dot(d, d) > 0.25)
		{
			discard;
		}
	}
	FragColor = uColor;
}
)";

	//射线与三角形求交（Möller-Trumbore）
	bool rayTriangle(const QVector3D& orig, const QVector3D& dir,
		const QVector3D& v0, const QVector3D& v1, const QVector3D& v2, float& t)
	{
		QVector3D e1 = v1 - v0;
		QVector3D e2 = v2 - v0;
		QVector3D p = QVector3D::crossProduct(dir, e2);
		float det = QVector3D::dotProduct(e1, p);
		if (qAbs(det) < 1e-8f)
		{
			return false;
		}

		float invDet = 1.0f / det;
		QVector3D s = orig - v0;
		float u = QVector3D::dotProduct(s, p) * invDet;
		if (u < 0.0f || u > 1.0f)
		{
			return false;
		}

		QVector3D q = QVector3D::crossProduct(s, e1);
		float v = QVector3D::dotProduct(dir, q) * invDet;
		if (v < 0.0f || u + v > 1.0f)
		{
			return false;
		}

		t = QVector3D::dotProduct(e2, q) * invDet;
		//t 为局部空间中的射线距离，模型坐标可能很大，不能限制上限，仅要求位于射线正方向
		return t > 1e-6f;
	}
}

Model3DView::Model3DView(LabelUiBase* ownerUi, QOpenGLWindow* parent)
	: QOpenGLWindow(NoPartialUpdate, parent)
	, m_ownerUi(ownerUi)
{
	QSurfaceFormat format;
	format.setVersion(3, 3);
	format.setProfile(QSurfaceFormat::CoreProfile);
	format.setDepthBufferSize(24);
	format.setSamples(4);
	setFormat(format);

	//与 MeshLab 一致：相机固定，初始 track 为单位变换
}

Model3DView::~Model3DView()
{
	m_ownerUi = nullptr;
	//在上下文仍然有效时释放 GL 资源，避免成员析构阶段访问已失效的上下文
	releaseGLResources();
}

Model3DWidget::Model3DWidget(LabelUiBase* ownerUi, QWidget* parent)
	: QWidget(parent)
{
	//内部 GL 窗口不指定父窗口，交给容器接管其生命周期
	m_view = new Model3DView(ownerUi);
	m_container = QWidget::createWindowContainer(m_view, this);
	m_container->setGeometry(rect());

	//GL 窗口本身不支持拖拽事件，由容器接收后转发
	m_container->installEventFilter(this);

	//默认不接收文件拖拽，只有 cfg 的 drag 属性为 true 时才打开
	setDragEnabled(false);

	//分组变化信号转发给外部
	connect(m_view, &Model3DView::groupsChanged, this, &Model3DWidget::groupsChanged);
}

void Model3DWidget::setDragEnabled(bool enabled)
{
	m_dragEnabled = enabled;
	setAcceptDrops(enabled);
	if (m_container != nullptr)
	{
		m_container->setAcceptDrops(enabled);
	}
}

Model3DWidget::~Model3DWidget()
{
	//GL 窗口由容器接管销毁，这里只清空指针
	m_view = nullptr;
	m_container = nullptr;
}

void Model3DWidget::resizeEvent(QResizeEvent* event)
{
	QWidget::resizeEvent(event);
	if (m_container)
	{
		m_container->setGeometry(rect());
	}
}

bool Model3DWidget::loadStlModel(const QString& filePath, QString* errMsg
	, int parentId, int* outGroupId)
{
	return m_view ? m_view->loadStlModel(filePath, errMsg, parentId, outGroupId) : false;
}

bool Model3DWidget::loadPlyModel(const QString& filePath, QString* errMsg
	, int parentId, int* outGroupId)
{
	return m_view ? m_view->loadPlyModel(filePath, errMsg, parentId, outGroupId) : false;
}

void Model3DWidget::clearAll()
{
	if (m_view)
	{
		m_view->clearAll();
	}
}

void Model3DView::getModel(OUT JH::Model& model) const
{
	model.Clear();

	//聚合当前可见分组的几何数据
	for (const auto& group : m_groups)
	{
		if (!group.visible)
		{
			continue;
		}

		model.AppendModel(group.model);
	}
}

bool Model3DWidget::getModel(OUT JH::Model& model) const
{
	if (m_view == nullptr)
	{
		return false;
	}

	m_view->getModel(model);
	return true;
}

bool Model3DView::setModel(const JH::Model& model
	, int parentId, int* outGroupId)
{
	//追加为一个新组，不覆盖已有模型
	return addGroup(model, m_defaultShowEdge, parentId, outGroupId) != 0;
}

bool Model3DWidget::setModel(const JH::Model& model
	, int parentId, int* outGroupId)
{
	if (m_view == nullptr)
	{
		return false;
	}

	return m_view->setModel(model, parentId, outGroupId);
}

void Model3DWidget::setShowModelEdges(bool show)
{
	if (m_view)
	{
		m_view->setShowModelEdges(show);
	}
}

void Model3DWidget::setShowInfo(bool show)
{
	if (m_view)
	{
		m_view->setShowInfo(show);
	}
}

void Model3DWidget::resetView()
{
	if (m_view)
	{
		m_view->resetView();
	}
}

/**
 * 释放 GL 资源（幂等）。
 * 必须在 OpenGL 上下文仍然有效时执行：成员对象（VAO/VBO/Program）自身的析构
 * 若在上下文失效后调用 GL 接口，就会在 ~Model3DView 阶段抛异常。
 */
void Model3DView::releaseGLResources()
{
	if (m_glResReleased)
	{
		return;
	}
	m_glResReleased = true;

	QOpenGLContext* ctx = context();
	if (ctx == nullptr || !ctx->isValid())
	{
		return;
	}

	makeCurrent();
	if (QOpenGLContext::currentContext() != ctx)
	{
		return;
	}

	m_modelVao.destroy();
	m_lineVao.destroy();
	m_pointVao.destroy();
	m_highlightVao.destroy();
	m_axisVao.destroy();

	m_modelPosVbo.destroy();
	m_modelNormalVbo.destroy();
	m_lineVbo.destroy();
	m_pointVbo.destroy();
	m_highlightVbo.destroy();
	m_axisVbo.destroy();

	m_modelProgram.removeAllShaders();
	m_simpleProgram.removeAllShaders();

	m_glReady = false;

	doneCurrent();
}

bool Model3DView::loadStlModel(const QString& filePath, QString* errMsg
	, int parentId, int* outGroupId)
{
	JH::Model model;
	//algorithmBase 的文件接口按 UTF-8 解析路径
	QByteArray path = filePath.toUtf8();
	int count = JH::StlFile::openStlFile(path.constData(), model.triangles);
	if (count <= 0 || model.IsEmpty())
	{
		if (errMsg)
		{
			*errMsg = QString("Failed to read stl file:%1").arg(filePath);
		}
		return false;
	}

	//追加为一个新组，不覆盖已有模型
	return addGroup(model, m_defaultShowEdge, parentId, outGroupId, filePath) != 0;
}

bool Model3DView::loadPlyModel(const QString& filePath, QString* errMsg
	, int parentId, int* outGroupId)
{
	//algorithmBase 的文件接口按 UTF-8 解析路径
	QByteArray path = filePath.toUtf8();

	JH::Model model;
	JH::PlyFile::readPlyFile(path.constData(), model);

	if (model.IsEmpty())
	{
		if (errMsg)
		{
			*errMsg = QString("Failed to read ply file:%1").arg(filePath);
		}
		return false;
	}

	//追加为一个新组
	return addGroup(model, m_defaultShowEdge, parentId, outGroupId, filePath) != 0;
}

void Model3DView::clearAll()
{
	//DeviceDeinit 等可能来自非 UI 线程，QWidget 操作必须回到所属线程执行
	if (QThread::currentThread() != thread())
	{
		QMetaObject::invokeMethod(this, [this]() { clearAll(); }, Qt::QueuedConnection);
		return;
	}

	const bool hadGroups = !m_groups.isEmpty();
	m_groups.clear();
	m_groupTree.Clear();
	m_drawRanges.clear();
	m_hasBbox = false;
	m_selection = SelectionInfo();
	m_needUpload = true;
	update();

	if (hadGroups)
	{
		emit groupsChanged();
	}
}

void Model3DView::setShowModelEdges(bool show)
{
	m_defaultShowEdge = show;
	bool changed = false;
	for (auto& group : m_groups)
	{
		if (group.showEdge != show)
		{
			group.showEdge = show;
			changed = true;
		}
	}
	m_needUpload = true;
	update();
	if (changed)
	{
		emit groupsChanged();
	}
}

void Model3DView::setShowInfo(bool show)
{
	m_showInfo = show;
	if (!show)
	{
		m_selection = SelectionInfo();
	}
	update();
}

void Model3DView::updateBoundingBox()
{
	auto addPoint = [this](const JH::Point3D& pt)
	{
		QVector3D p(static_cast<float>(pt.x), static_cast<float>(pt.y), static_cast<float>(pt.z));
		if (!m_hasBbox)
		{
			m_bboxMin = p;
			m_bboxMax = p;
			m_hasBbox = true;
		}
		else
		{
			m_bboxMin.setX(qMin(m_bboxMin.x(), p.x()));
			m_bboxMin.setY(qMin(m_bboxMin.y(), p.y()));
			m_bboxMin.setZ(qMin(m_bboxMin.z(), p.z()));
			m_bboxMax.setX(qMax(m_bboxMax.x(), p.x()));
			m_bboxMax.setY(qMax(m_bboxMax.y(), p.y()));
			m_bboxMax.setZ(qMax(m_bboxMax.z(), p.z()));
		}
	};

	//包围盒覆盖所有分组（含隐藏），保证视角复位时的取景稳定
	for (const auto& group : m_groups)
	{

		auto& triangles = group.model.triangles;
		for (size_t i = 0; i < triangles.size(); ++i)
		{
			addPoint(triangles[i].m_pointA);
			addPoint(triangles[i].m_pointB);
			addPoint(triangles[i].m_pointC);
		}

		auto& segments = group.model.segments;
		for (size_t i = 0; i < segments.size(); ++i)
		{
			addPoint(segments[i].m_pointA);
			addPoint(segments[i].m_pointB);
		}

		auto& points = group.model.points;
		for (size_t i = 0; i < points.size(); ++i)
		{
			addPoint(points[i]);
		}
	}
}

void Model3DView::resetView()
{
	//MeshLab GLArea::resetTrackBall：track 复位，模型对角线归一化为 3
	m_trackball.reset();

	if (m_hasBbox)
	{
		float diagonal = (m_bboxMax - m_bboxMin).length();
		if (diagonal > 0.0f)
		{
			m_trackball.sca = 3.0f / diagonal;
			m_trackball.tra = -(m_bboxMin + m_bboxMax) * 0.5f;
		}
	}

	update();
}

void Model3DView::initializeGL()
{
	//不使用 QOpenGLFunctions_3_3_Core 继承：它持有上下文后端的引用计数，
	//上下文先于控件销毁时其基类析构会触发 Qt 断言。这里直接使用上下文自带的函数对象。
	m_funcs = context()->functions();
	m_polygonMode = reinterpret_cast<void (*)(GLenum, GLenum)>(context()->getProcAddress("glPolygonMode"));

	m_funcs->glClearColor(0.12f, 0.13f, 0.15f, 1.0f);
	m_funcs->glEnable(GL_DEPTH_TEST);
	m_funcs->glEnable(GL_PROGRAM_POINT_SIZE);

	m_modelProgram.addShaderFromSourceCode(QOpenGLShader::Vertex, kModelVertexShader);
	m_modelProgram.addShaderFromSourceCode(QOpenGLShader::Fragment, kModelFragmentShader);
	m_modelProgram.link();

	m_simpleProgram.addShaderFromSourceCode(QOpenGLShader::Vertex, kSimpleVertexShader);
	m_simpleProgram.addShaderFromSourceCode(QOpenGLShader::Fragment, kSimpleFragmentShader);
	m_simpleProgram.link();

	//坐标轴：三条从原点出发的单位轴，末端带箭头（每轴两个分叉）
	static const float axisVertices[] = {
		//X 轴 + 箭头
		0.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,  0.86f,  0.05f, 0.0f,
		1.0f, 0.0f, 0.0f,  0.86f, -0.05f, 0.0f,
		//Y 轴 + 箭头
		0.0f, 0.0f, 0.0f,  0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,  0.05f, 0.86f, 0.0f,
		0.0f, 1.0f, 0.0f, -0.05f, 0.86f, 0.0f,
		//Z 轴 + 箭头
		0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,  0.05f, 0.0f, 0.86f,
		0.0f, 0.0f, 1.0f, -0.05f, 0.0f, 0.86f
	};
	m_axisVao.create();
	m_axisVao.bind();
	m_axisVbo.create();
	m_axisVbo.bind();
	m_axisVbo.allocate(axisVertices, static_cast<int>(sizeof(axisVertices)));
	m_funcs->glEnableVertexAttribArray(0);
	m_funcs->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
	m_axisVao.release();

	m_glReady = true;
}

void Model3DView::resizeGL(int w, int h)
{
	if (m_funcs == nullptr)
	{
		return;
	}

	const qreal dpr = devicePixelRatio();
	m_funcs->glViewport(0, 0, static_cast<int>(w * dpr), static_cast<int>(h * dpr));
	m_trackball.setViewport(w, h);
}

void Model3DView::uploadAll()
{
	m_needUpload = false;
	m_drawRanges.clear();

	std::vector<float> positions;	//三角面顶点位置（每个三角形 9 个 float）
	std::vector<float> normals;		//三角面法线（每个三角形 9 个 float）
	std::vector<float> linePos;		//线段顶点（每段 6 个 float）
	std::vector<float> pointPos;	//点（每个点 3 个 float）

	//聚合所有可见分组，并记录每组在全局 VBO 中的绘制范围
	for (const auto& group : m_groups)
	{
		if (!group.visible)
		{
			continue;
		}

		GroupDrawRange range;
		range.showEdge = group.showEdge;

		range.triOffset = static_cast<int>(positions.size() / 3);

		auto& triangles = group.model.triangles;
		for (size_t i = 0; i < triangles.size(); ++i)
		{
			const JH::Triangle3D& triangle = triangles[i];
			for (int k = 0; k < 3; ++k)
			{
				positions.push_back(static_cast<float>(triangle.m_points[k].x));
				positions.push_back(static_cast<float>(triangle.m_points[k].y));
				positions.push_back(static_cast<float>(triangle.m_points[k].z));
			}

			JH::Point3D normal = triangle.m_normal;
			if (normal.mold() < 1e-9)
			{
				normal = triangle.calcNormal();
			}
			normal.normalize();
			for (int k = 0; k < 3; ++k)
			{
				normals.push_back(static_cast<float>(normal.x));
				normals.push_back(static_cast<float>(normal.y));
				normals.push_back(static_cast<float>(normal.z));
			}
		}
		range.triCount = static_cast<int>(triangles.size() * 3);

		range.lineOffset = static_cast<int>(linePos.size() / 3);
		auto& segments = group.model.segments;
		for (size_t i = 0; i < segments.size(); ++i)
		{
			const JH::LineSegment& segment = segments[i];
			linePos.push_back(static_cast<float>(segment.m_pointA.x));
			linePos.push_back(static_cast<float>(segment.m_pointA.y));
			linePos.push_back(static_cast<float>(segment.m_pointA.z));
			linePos.push_back(static_cast<float>(segment.m_pointB.x));
			linePos.push_back(static_cast<float>(segment.m_pointB.y));
			linePos.push_back(static_cast<float>(segment.m_pointB.z));
		}
		range.lineCount = static_cast<int>(segments.size() * 2);

		range.pointOffset = static_cast<int>(pointPos.size() / 3);
		auto& points = group.model.points;
		for (size_t i = 0; i < points.size(); ++i)
		{
			pointPos.push_back(static_cast<float>(points[i].x));
			pointPos.push_back(static_cast<float>(points[i].y));
			pointPos.push_back(static_cast<float>(points[i].z));
		}
		range.pointCount = static_cast<int>(points.size());

		m_drawRanges.push_back(range);
	}

	// 三角面模型
	if (!positions.empty())
	{
		if (!m_modelVao.isCreated())
		{
			m_modelVao.create();
		}
		m_modelVao.bind();

		if (!m_modelPosVbo.isCreated())
		{
			m_modelPosVbo.create();
		}
		m_modelPosVbo.bind();
		m_modelPosVbo.allocate(positions.data(), static_cast<int>(positions.size() * sizeof(float)));
		m_funcs->glEnableVertexAttribArray(0);
		m_funcs->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

		if (!m_modelNormalVbo.isCreated())
		{
			m_modelNormalVbo.create();
		}
		m_modelNormalVbo.bind();
		m_modelNormalVbo.allocate(normals.data(), static_cast<int>(normals.size() * sizeof(float)));
		m_funcs->glEnableVertexAttribArray(1);
		m_funcs->glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

		m_modelVao.release();
	}

	// 线段
	if (!linePos.empty())
	{
		if (!m_lineVao.isCreated())
		{
			m_lineVao.create();
		}
		m_lineVao.bind();

		if (!m_lineVbo.isCreated())
		{
			m_lineVbo.create();
		}
		m_lineVbo.bind();
		m_lineVbo.allocate(linePos.data(), static_cast<int>(linePos.size() * sizeof(float)));
		m_funcs->glEnableVertexAttribArray(0);
		m_funcs->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

		m_lineVao.release();
	}

	// 点
	if (!pointPos.empty())
	{
		if (!m_pointVao.isCreated())
		{
			m_pointVao.create();
		}
		m_pointVao.bind();

		if (!m_pointVbo.isCreated())
		{
			m_pointVbo.create();
		}
		m_pointVbo.bind();
		m_pointVbo.allocate(pointPos.data(), static_cast<int>(pointPos.size() * sizeof(float)));
		m_funcs->glEnableVertexAttribArray(0);
		m_funcs->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

		m_pointVao.release();
	}

	//数据被清空时释放对应的 GPU 显存（VAO/VBO 对象保留，仅归还显存）
	auto releaseBuffer = [](QOpenGLBuffer& buffer)
	{
		if (buffer.isCreated())
		{
			buffer.bind();
			buffer.allocate(nullptr, 0);
			buffer.release();
		}
	};
	if (positions.empty())
	{
		releaseBuffer(m_modelPosVbo);
		releaseBuffer(m_modelNormalVbo);
	}
	if (linePos.empty())
	{
		releaseBuffer(m_lineVbo);
	}
	if (pointPos.empty())
	{
		releaseBuffer(m_pointVbo);
	}
}

void Model3DView::paintGL()
{
	const qreal dpr = devicePixelRatio();
	m_funcs->glViewport(0, 0, static_cast<int>(width() * dpr), static_cast<int>(height() * dpr));

	//上一帧末尾的 QPainter 会修改 GL 状态，这里必须显式恢复，否则深度测试失效导致模型穿透
	m_funcs->glEnable(GL_DEPTH_TEST);
	m_funcs->glDepthMask(GL_TRUE);
	m_funcs->glDepthFunc(GL_LESS);
	m_funcs->glDisable(GL_BLEND);

	m_funcs->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	if (!m_glReady)
	{
		return;
	}
	if (m_needUpload)
	{
		uploadAll();
	}

	//MeshLab 固定相机：fov 60，cameraDist = 1.75 / tan(fov/2)
	float fov = 60.0f;
	float cameraDist = m_trackball.cameraDistance();
	float aspect = height() > 0 ? static_cast<float>(width()) / static_cast<float>(height()) : 1.0f;
	float nearPlane = cameraDist * 0.1f;	//clipRatioNearDefault
	float farPlane = cameraDist * 500.0f;	//clipRatioFarDefault

	QMatrix4x4 projection;
	projection.perspective(fov, aspect, nearPlane, farPlane);

	QMatrix4x4 view;
	view.lookAt(QVector3D(0.0f, 0.0f, cameraDist), QVector3D(0.0f, 0.0f, 0.0f), QVector3D(0.0f, 1.0f, 0.0f));

	//trackball.Apply：模型变换，而不是相机变换
	QMatrix4x4 mvp = projection * view * m_trackball.matrix();

	// 三角面模型（按可见分组绘制，边线显示由各组的 showEdge 决定）
	{
		bool hasTri = false;
		bool hasEdge = false;
		for (const auto& range : m_drawRanges)
		{
			if (range.triCount > 0)
			{
				hasTri = true;
				if (range.showEdge)
				{
					hasEdge = true;
				}
			}
		}

		if (hasTri)
		{
			m_funcs->glEnable(GL_POLYGON_OFFSET_FILL);
			m_funcs->glPolygonOffset(1.0f, 1.0f);
			m_modelProgram.bind();
			m_modelProgram.setUniformValue("uMVP", mvp);
			m_modelProgram.setUniformValue("uModel", m_trackball.matrix());
			m_modelProgram.setUniformValue("uColor", QVector3D(0.62f, 0.66f, 0.74f));
			m_modelVao.bind();
			for (const auto& range : m_drawRanges)
			{
				if (range.triCount > 0)
				{
					m_funcs->glDrawArrays(GL_TRIANGLES, range.triOffset, range.triCount);
				}
			}
			m_modelVao.release();
			m_modelProgram.release();
			m_funcs->glDisable(GL_POLYGON_OFFSET_FILL);

			// 模型边线（仅对 showEdge=true 的分组生效，不影响单独加载的线段）
			if (hasEdge)
			{
				m_simpleProgram.bind();
				m_simpleProgram.setUniformValue("uMVP", mvp);
				m_simpleProgram.setUniformValue("uColor", QVector4D(0.05f, 0.05f, 0.05f, 1.0f));
				m_simpleProgram.setUniformValue("uPointSize", 1.0f);
				m_funcs->glLineWidth(1.0f);
				if (m_polygonMode)
				{
					m_polygonMode(GL_FRONT_AND_BACK, GL_LINE);
				}
				m_modelVao.bind();
				for (const auto& range : m_drawRanges)
				{
					if (range.showEdge && range.triCount > 0)
					{
						m_funcs->glDrawArrays(GL_TRIANGLES, range.triOffset, range.triCount);
					}
				}
				m_modelVao.release();
				if (m_polygonMode)
				{
					m_polygonMode(GL_FRONT_AND_BACK, GL_FILL);
				}
				m_simpleProgram.release();
			}
		}
	}

	// 线段（按可见分组绘制）
	{
		bool hasSeg = false;
		for (const auto& range : m_drawRanges)
		{
			if (range.lineCount > 0)
			{
				hasSeg = true;
				break;
			}
		}
		if (hasSeg)
		{
			m_simpleProgram.bind();
			m_simpleProgram.setUniformValue("uMVP", mvp);
			m_simpleProgram.setUniformValue("uColor", QVector4D(1.0f, 0.82f, 0.15f, 1.0f));
			m_simpleProgram.setUniformValue("uPointSize", 1.0f);
			m_funcs->glLineWidth(1.5f);
			m_lineVao.bind();
			for (const auto& range : m_drawRanges)
			{
				if (range.lineCount > 0)
				{
					m_funcs->glDrawArrays(GL_LINES, range.lineOffset, range.lineCount);
				}
			}
			m_lineVao.release();
			m_simpleProgram.release();
		}
	}

	// 点（按可见分组绘制）
	{
		bool hasPt = false;
		for (const auto& range : m_drawRanges)
		{
			if (range.pointCount > 0)
			{
				hasPt = true;
				break;
			}
		}
		if (hasPt)
		{
			m_simpleProgram.bind();
			m_simpleProgram.setUniformValue("uMVP", mvp);
			m_simpleProgram.setUniformValue("uColor", QVector4D(0.20f, 0.90f, 1.0f, 1.0f));
			m_simpleProgram.setUniformValue("uPointSize", 4.0f);
			m_pointVao.bind();
			for (const auto& range : m_drawRanges)
			{
				if (range.pointCount > 0)
				{
					m_funcs->glDrawArrays(GL_POINTS, range.pointOffset, range.pointCount);
				}
			}
			m_pointVao.release();
			m_simpleProgram.release();
		}
	}

	// 选中信息高亮：面片三条边加宽、选中点加宽加亮
	if (m_showInfo && m_selection.valid)
	{
		auto uploadHighlight = [this](const float* data, int floatCount)
		{
			if (!m_highlightVao.isCreated())
			{
				m_highlightVao.create();
			}
			m_highlightVao.bind();

			if (!m_highlightVbo.isCreated())
			{
				m_highlightVbo.create();
			}
			m_highlightVbo.bind();
			m_highlightVbo.allocate(data, floatCount * static_cast<int>(sizeof(float)));
			m_funcs->glEnableVertexAttribArray(0);
			m_funcs->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
			m_highlightVao.release();
		};

		//高亮始终可见
		m_funcs->glDisable(GL_DEPTH_TEST);

		if (m_selection.isPoint)
		{
			float p[3] = { m_selection.point.x(), m_selection.point.y(), m_selection.point.z() };
			uploadHighlight(p, 3);

			m_simpleProgram.bind();
			m_simpleProgram.setUniformValue("uMVP", mvp);
			m_simpleProgram.setUniformValue("uColor", QVector4D(1.0f, 0.30f, 0.90f, 1.0f));	//亮品红
			m_simpleProgram.setUniformValue("uPointSize", 5.0f);	//普通点 4，加宽 1 像素
			m_simpleProgram.setUniformValue("uRoundPoint", 1.0f);	//圆点
			m_highlightVao.bind();
			m_funcs->glDrawArrays(GL_POINTS, 0, 1);
			m_highlightVao.release();
			m_simpleProgram.setUniformValue("uRoundPoint", 0.0f);
			m_simpleProgram.release();
		}
		else
		{
			const QVector3D& a = m_selection.tri[0];
			const QVector3D& b = m_selection.tri[1];
			const QVector3D& c = m_selection.tri[2];
			float lines[18] = {
				a.x(), a.y(), a.z(), b.x(), b.y(), b.z(),
				b.x(), b.y(), b.z(), c.x(), c.y(), c.z(),
				c.x(), c.y(), c.z(), a.x(), a.y(), a.z()
			};
			uploadHighlight(lines, 18);

			m_simpleProgram.bind();
			m_simpleProgram.setUniformValue("uMVP", mvp);
			m_simpleProgram.setUniformValue("uColor", QVector4D(1.0f, 0.25f, 0.20f, 1.0f));	//亮红
			m_simpleProgram.setUniformValue("uPointSize", 1.0f);
			m_simpleProgram.setUniformValue("uRoundPoint", 0.0f);
			m_funcs->glLineWidth(2.0f);	//普通边线 1，加宽 1 像素
			m_highlightVao.bind();
			m_funcs->glDrawArrays(GL_LINES, 0, 6);
			m_highlightVao.release();
			m_simpleProgram.release();
		}

		m_funcs->glEnable(GL_DEPTH_TEST);
	}

	// 坐标轴：固定显示在窗口中心，方向随模型旋转
	QMatrix4x4 axisView;
	axisView.rotate(m_trackball.rot);

	QMatrix4x4 axisProjection;
	axisProjection.ortho(-aspect, aspect, -1.0f, 1.0f, -1.0f, 1.0f);

	QMatrix4x4 axisScale;
	axisScale.scale(0.28f);

	QMatrix4x4 axisMvp = axisProjection * axisView * axisScale;

	m_funcs->glDisable(GL_DEPTH_TEST);
	m_funcs->glLineWidth(2.0f);
	m_simpleProgram.bind();
	m_simpleProgram.setUniformValue("uMVP", axisMvp);
	m_simpleProgram.setUniformValue("uPointSize", 1.0f);
	m_axisVao.bind();

	const QVector4D axisColors[3] = {
		QVector4D(0.95f, 0.28f, 0.28f, 1.0f),	//X 红
		QVector4D(0.30f, 0.90f, 0.35f, 1.0f),	//Y 绿
		QVector4D(0.35f, 0.55f, 1.00f, 1.0f)	//Z 蓝
	};
	for (int i = 0; i < 3; i++)
	{
		m_simpleProgram.setUniformValue("uColor", axisColors[i]);
		m_funcs->glDrawArrays(GL_LINES, i * 6, 6);	//1 段轴线 + 2 段箭头
	}

	m_axisVao.release();
	m_simpleProgram.release();
	m_funcs->glEnable(GL_DEPTH_TEST);

	//坐标轴方向标签
	const char* axisNames[3] = { "X", "Y", "Z" };
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);

	QFont font = painter.font();
	font.setBold(true);
	font.setPointSizeF(10.0);
	painter.setFont(font);

	/**
	 * 用字形轮廓绘制文字，而不是 QPainter::drawText。
	 * Qt 6.9 下 drawText 会把字形缓存成 GL 纹理（QFontEngineGlyphCache），
	 * 该缓存在程序退出阶段被销毁时会访问已释放的数据导致崩溃；
	 * 直接填充字形轮廓不产生这类缓存。
	 */
	auto drawTextPath = [&painter](const QRectF& rect, const QString& text, const QColor& color, bool center)
	{
		if (text.isEmpty())
		{
			return;
		}

		QRectF br = QFontMetricsF(painter.font()).boundingRect(text);
		QPointF pos;
		if (center)
		{
			pos.setX(rect.x() + (rect.width() - br.width()) * 0.5 - br.x());
			pos.setY(rect.y() + (rect.height() - br.height()) * 0.5 - br.y());
		}
		else
		{
			pos.setX(rect.x() - br.x());
			pos.setY(rect.y() + (rect.height() - br.height()) * 0.5 - br.y());
		}

		QPainterPath path;
		path.addText(pos, painter.font(), text);
		painter.fillPath(path, color);
	};

	float halfW = width() * 0.5f;
	float halfH = height() * 0.5f;

	for (int i = 0; i < 3; i++)
	{
		QVector3D axis(0.0f, 0.0f, 0.0f);
		axis[i] = 1.0f;

		//轴端点在窗口上的位置
		QVector3D p = axisView.map(axis);
		float ndcX = p.x() * 0.28f / aspect;
		float ndcY = p.y() * 0.28f;
		float sx = (ndcX * 0.5f + 0.5f) * width();
		float sy = (0.5f - ndcY * 0.5f) * height();

		//沿轴方向向外偏移
		float dx = sx - halfW;
		float dy = sy - halfH;
		float len = qSqrt(dx * dx + dy * dy);
		if (len > 1e-3f)
		{
			dx = dx / len * 12.0f;
			dy = dy / len * 12.0f;
		}

		drawTextPath(QRectF(sx + dx - 10.0f, sy + dy - 10.0f, 20.0f, 20.0f),
			QString::fromLatin1(axisNames[i]),
			QColor::fromRgbF(axisColors[i].x(), axisColors[i].y(), axisColors[i].z()),
			true);
	}

	//选中点/面片顶点的坐标显示在对应屏幕位置
	if (m_showInfo && m_selection.valid)
	{
		QFont infoFont = painter.font();
		infoFont.setPointSize(9);
		infoFont.setBold(false);
		painter.setFont(infoFont);

		auto drawCoord = [this, &drawTextPath, &mvp](const QVector3D& p, const QString& label)
		{
			QVector4D clip = mvp * QVector4D(p, 1.0f);
			if (clip.w() <= 0.0f)
			{
				return;
			}

			float sx = (clip.x() / clip.w() * 0.5f + 0.5f) * width();
			float sy = (0.5f - clip.y() / clip.w() * 0.5f) * height();

			QString text = QString("%1(%2, %3, %4)")
				.arg(label)
				.arg(p.x(), 0, 'f', 3)
				.arg(p.y(), 0, 'f', 3)
				.arg(p.z(), 0, 'f', 3);

			QRectF rect(sx + 8.0, sy - 10.0, 260.0, 20.0);
			drawTextPath(rect.translated(1.0, 1.0), text, QColor(0, 0, 0), false);
			drawTextPath(rect, text, QColor(255, 240, 130), false);
		};

		if (m_selection.isPoint)
		{
			drawCoord(m_selection.point, QString());
		}
		else
		{
			drawCoord(m_selection.tri[0], "P0 ");
			drawCoord(m_selection.tri[1], "P1 ");
			drawCoord(m_selection.tri[2], "P2 ");
		}
	}
}

void Model3DView::mousePressEvent(QMouseEvent* event)
{
	//MeshLab GLArea::mousePressEvent：交给 Trackball 处理
	m_trackball.setViewport(width(), height());

	if (m_showInfo && event->button() == Qt::LeftButton)
	{
		//单击拾取点/面片，记录选中信息用于高亮与坐标显示
		QVector3D alignPoint;
		SelectionInfo selection;
		if (pickModelPoint(event->pos(), alignPoint, &selection))
		{
			m_selection = selection;
			//拾取信息状态下，单击选中的点/面片同样上报
			reportSelection(selection);
		}
		else
		{
			m_selection = SelectionInfo();
		}
	}

	m_trackball.mouseDown(event->pos(), event->button(), event->modifiers());
	update();
	QOpenGLWindow::mousePressEvent(event);
}

void Model3DView::mouseMoveEvent(QMouseEvent* event)
{
	m_trackball.mouseMove(event->pos());
	update();
	QOpenGLWindow::mouseMoveEvent(event);
}

void Model3DView::mouseReleaseEvent(QMouseEvent* event)
{
	m_trackball.mouseUp(event->button(), event->modifiers());
	update();
	QOpenGLWindow::mouseReleaseEvent(event);
}

void Model3DView::wheelEvent(QWheelEvent* event)
{
	//Trackball::MouseWheel -> ScaleMode
	float notch = event->angleDelta().y() / 120.0f;
	if (notch != 0.0f)
	{
		m_trackball.mouseWheel(notch);
		update();
	}
	QOpenGLWindow::wheelEvent(event);
}

void Model3DView::mouseDoubleClickEvent(QMouseEvent* event)
{
	if (event->button() == Qt::LeftButton)
	{
		QVector3D point;
		SelectionInfo selection;
		if (pickModelPoint(event->pos(), point, &selection))
		{
			//双击选中点/面片：记录选中信息、移动到原点，并通过 DeviceReport 上报坐标
			m_selection = selection;
			m_trackball.tra = -point;
			//拾取信息状态下，按下事件已上报过，这里避免重复上报
			if (!m_showInfo)
			{
				reportSelection(selection);
			}
			update();
		}
	}
	QOpenGLWindow::mouseDoubleClickEvent(event);
}

/**
*      通过所属 UI 驱动上报选中的点/面片坐标信息
*/
void Model3DView::reportSelection(const SelectionInfo& selection)
{
	if (m_ownerUi == nullptr || !selection.valid)
	{
		return;
	}

	char jsonText[768] = { 0 };
	if (selection.isPoint)
	{
		snprintf(jsonText, sizeof(jsonText),"P:(%.6f,%.6f,%.6f)",
			static_cast<double>(selection.point.x()),
			static_cast<double>(selection.point.y()),
			static_cast<double>(selection.point.z()));
	}
	else
	{
		snprintf(jsonText, sizeof(jsonText),"T:(%.6f,%.6f,%.6f)(%.6f,%.6f,%.6f)(%.6f,%.6f,%.6f)",
			static_cast<double>(selection.tri[0].x()), static_cast<double>(selection.tri[0].y()), static_cast<double>(selection.tri[0].z()),
			static_cast<double>(selection.tri[1].x()), static_cast<double>(selection.tri[1].y()), static_cast<double>(selection.tri[1].z()),
			static_cast<double>(selection.tri[2].x()), static_cast<double>(selection.tri[2].y()), static_cast<double>(selection.tri[2].z()));
	}

	OssTime st;
	OssGetLocalTime(&st);
	OssJson reportData;
	reportData["deviceId"] = m_ownerUi->GetDeviceId();
	
	auto& msg = reportData["msg"];
	msg["dateTime"].Format("%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
	msg["info"] = jsonText;
	if (m_ownerUi->DeviceReport(LD_RUNNING_INFO, reportData) == 0)
	{
		m_ownerUi->WriteLog("3DShow DeviceReport selection failed\n");
	}
}

bool Model3DView::pickModelPoint(const QPoint& pos, QVector3D& point, SelectionInfo* selection) const
{
	//统计可见分组是否有可拾取数据
	bool hasPickable = false;
	for (const auto& group : m_groups)
	{
		if (group.visible && (!group.model.triangles.empty() || !group.model.points.empty()))
		{
			hasPickable = true;
			break;
		}
	}
	if (!hasPickable || width() <= 0 || height() <= 0)
	{
		return false;
	}

	//与 paintGL 相同的固定相机与模型变换
	float fov = 60.0f;
	float cameraDist = m_trackball.cameraDistance();
	float aspect = static_cast<float>(width()) / static_cast<float>(height());

	QMatrix4x4 projection;
	projection.perspective(fov, aspect, cameraDist * 0.1f, cameraDist * 500.0f);

	QMatrix4x4 view;
	view.lookAt(QVector3D(0.0f, 0.0f, cameraDist), QVector3D(0.0f, 0.0f, 0.0f), QVector3D(0.0f, 1.0f, 0.0f));

	QMatrix4x4 model = m_trackball.matrix();
	QMatrix4x4 mvp = projection * view * model;

	bool ok = false;
	QMatrix4x4 invModel = model.inverted(&ok);
	if (!ok)
	{
		return false;
	}

	//屏幕坐标 -> 世界空间射线（相机固定，方向即视图方向）
	float ndcX = (pos.x() / static_cast<float>(width())) * 2.0f - 1.0f;
	float ndcY = 1.0f - (pos.y() / static_cast<float>(height())) * 2.0f;
	float tanHalf = qTan(qDegreesToRadians(fov * 0.5f));

	QVector3D worldOrigin(0.0f, 0.0f, cameraDist);
	QVector3D worldDir = QVector3D(ndcX * tanHalf * aspect, ndcY * tanHalf, -1.0f).normalized();

	//变换到模型局部坐标后再求交，返回的 point 也是局部坐标
	QVector3D nearPoint = invModel.map(worldOrigin);
	QVector3D rayDir = invModel.mapVector(worldDir).normalized();

	//点和面片统一按射线距离比较，取最近者，避免选中被遮挡的远景元素
	float bestT = 1e30f;
	const ModelGroup* bestTriGroup = nullptr;
	int bestTriangle = -1;
	const ModelGroup* bestPtGroup = nullptr;
	int bestPointIndex = -1;

	//面片候选：射线与三角面求交（遍历所有可见分组）
	for (const auto& group : m_groups)
	{
		if (!group.visible)
		{
			continue;
		}

		auto& triangles = group.model.triangles;
		for (size_t i = 0; i < triangles.size(); ++i)
		{
			const JH::Triangle3D& triangle = triangles[i];
			QVector3D v0(static_cast<float>(triangle.m_pointA.x), static_cast<float>(triangle.m_pointA.y), static_cast<float>(triangle.m_pointA.z));
			QVector3D v1(static_cast<float>(triangle.m_pointB.x), static_cast<float>(triangle.m_pointB.y), static_cast<float>(triangle.m_pointB.z));
			QVector3D v2(static_cast<float>(triangle.m_pointC.x), static_cast<float>(triangle.m_pointC.y), static_cast<float>(triangle.m_pointC.z));

			float t = 0.0f;
			if (rayTriangle(nearPoint, rayDir, v0, v1, v2, t) && t < bestT)
			{
				bestT = t;
				bestTriGroup = &group;
				bestTriangle = static_cast<int>(i);
				bestPtGroup = nullptr;
				bestPointIndex = -1;
			}
		}
	}

	//点候选：屏幕距离阈值内的点，按其沿射线的深度参与比较（遍历所有可见分组）
	const float kPointPickRadius = 6.0f;	//像素
	for (const auto& group : m_groups)
	{
		if (!group.visible)
		{
			continue;
		}

		auto& points = group.model.points;
		for (size_t i = 0; i < points.size(); ++i)
		{
			const JH::Point3D& pt = points[i];
			QVector3D localPoint(static_cast<float>(pt.x), static_cast<float>(pt.y), static_cast<float>(pt.z));

			QVector4D clip = mvp * QVector4D(localPoint, 1.0f);
			if (clip.w() <= 0.0f)
			{
				continue;
			}

			float sx = (clip.x() / clip.w() * 0.5f + 0.5f) * width();
			float sy = (0.5f - clip.y() / clip.w() * 0.5f) * height();
			float dx = sx - pos.x();
			float dy = sy - pos.y();
			if (dx * dx + dy * dy > kPointPickRadius * kPointPickRadius)
			{
				continue;
			}

			float t = QVector3D::dotProduct(localPoint - nearPoint, rayDir);
			if (t <= 0.0f || t >= bestT)
			{
				continue;
			}

			bestT = t;
			bestPtGroup = &group;
			bestPointIndex = static_cast<int>(i);
			bestTriGroup = nullptr;
			bestTriangle = -1;
		}
	}

	if (bestPtGroup != nullptr && bestPointIndex >= 0)
	{
		const JH::Point3D& pt = bestPtGroup->model.points[bestPointIndex];
		point = QVector3D(static_cast<float>(pt.x), static_cast<float>(pt.y), static_cast<float>(pt.z));
		if (selection)
		{
			selection->valid = true;
			selection->isPoint = true;
			selection->point = point;
		}
		return true;
	}

	if (bestTriGroup != nullptr && bestTriangle >= 0)
	{
		//双击命中面片时，以该面片的重心作为对齐点，使整个面片居中到原点
		const JH::Triangle3D& triangle = bestTriGroup->model.triangles[bestTriangle];
		point = QVector3D(
			static_cast<float>((triangle.m_pointA.x + triangle.m_pointB.x + triangle.m_pointC.x) / 3.0),
			static_cast<float>((triangle.m_pointA.y + triangle.m_pointB.y + triangle.m_pointC.y) / 3.0),
			static_cast<float>((triangle.m_pointA.z + triangle.m_pointB.z + triangle.m_pointC.z) / 3.0));

		if (selection)
		{
			selection->valid = true;
			selection->isPoint = false;
			selection->tri[0] = QVector3D(static_cast<float>(triangle.m_pointA.x), static_cast<float>(triangle.m_pointA.y), static_cast<float>(triangle.m_pointA.z));
			selection->tri[1] = QVector3D(static_cast<float>(triangle.m_pointB.x), static_cast<float>(triangle.m_pointB.y), static_cast<float>(triangle.m_pointB.z));
			selection->tri[2] = QVector3D(static_cast<float>(triangle.m_pointC.x), static_cast<float>(triangle.m_pointC.y), static_cast<float>(triangle.m_pointC.z));
		}
		return true;
	}
	return false;
}

namespace
{
	/**
	 * 拖入内容中是否包含受支持的文件(stl/ply)
	 */
	bool hasSupportedDropFile(const QMimeData* mimeData)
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
}

/**
 * 加载拖拽进入窗口的文件：stl 作为三角面模型，ply 作为线段与点
 */
void Model3DView::loadDroppedFiles(const QMimeData* mimeData)
{
	if (mimeData == nullptr)
	{
		return;
	}

	for (const QUrl& url : mimeData->urls())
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

		QString errMsg;
		const bool loadOk = (suffix == "stl")
			? loadStlModel(filePath, &errMsg)
			: loadPlyModel(filePath, &errMsg);
		if (!loadOk && m_ownerUi != nullptr)
		{
			m_ownerUi->WriteLog("拖拽加载%s失败:%s,%s\n"
				, suffix.toUtf8().constData()
				, filePath.toUtf8().constData()
				, errMsg.toUtf8().constData());
		}
	}
}

namespace
{
	//在纯 ID 层级树中查找节点
	OssJson* findTreeNode(OssJson& nodes, int id)
	{
		if (nodes.ValueType() != JSON_ARRAY_VAL)
		{
			return nullptr;
		}
		for (int i = 0; i < nodes.Size(); ++i)
		{
			OssJson& node = nodes[i];
			if (node["id"].asInt() == id)
			{
				return &node;
			}
			if (OssJson* found = findTreeNode(node["children"], id))
			{
				return found;
			}
		}
		return nullptr;
	}

	const OssJson* findTreeNode(const OssJson& nodes, int id)
	{
		if (nodes.ValueType() != JSON_ARRAY_VAL)
		{
			return nullptr;
		}
		for (int i = 0; i < nodes.Size(); ++i)
		{
			const OssJson& node = nodes[i];
			if (node["id"].asInt() == id)
			{
				return &node;
			}
			if (const OssJson* found = findTreeNode(node["children"], id))
			{
				return found;
			}
		}
		return nullptr;
	}

	//parentId 为 0 时返回根数组，否则返回其父节点的 children 数组
	OssJson* findChildArray(OssJson& tree, int parentId)
	{
		if (parentId == 0)
		{
			return &tree;
		}
		OssJson* parent = findTreeNode(tree, parentId);
		return parent != nullptr ? &(*parent)["children"] : nullptr;
	}

	int findTreeParentId(const OssJson& nodes, int id, int parentId = 0)
	{
		if (nodes.ValueType() != JSON_ARRAY_VAL)
		{
			return -1;
		}
		for (int i = 0; i < nodes.Size(); ++i)
		{
			const OssJson& node = nodes[i];
			const int nodeId = node["id"].asInt();
			if (nodeId == id)
			{
				return parentId;
			}
			const int foundParent = findTreeParentId(node["children"], id, nodeId);
			if (foundParent >= 0)
			{
				return foundParent;
			}
		}
		return -1;
	}

	bool treeContains(const OssJson& node, int id)
	{
		if (node["id"].asInt() == id)
		{
			return true;
		}
		const OssJson& children = node["children"];
		if (children.ValueType() != JSON_ARRAY_VAL)
		{
			return false;
		}
		for (int i = 0; i < children.Size(); ++i)
		{
			if (treeContains(children[i], id))
			{
				return true;
			}
		}
		return false;
	}
}

//收集节点及其全部子节点的 ID
void collectTreeNodeIds(const OssJson& node, std::vector<int>& ids)
{
	const int id = node["id"].asInt();
	if (id > 0)
	{
		ids.push_back(id);
	}
	const OssJson& children = node["children"];
	if (children.ValueType() != JSON_ARRAY_VAL)
	{
		return;
	}
	for (int i = 0; i < children.Size(); ++i)
	{
		collectTreeNodeIds(children[i], ids);
	}
}

/**
 * 追加一个分组，返回新分组 ID（失败返回 0）
 */
int Model3DView::addGroup(const JH::Model& model, bool showEdge
	, int parentId, int* outGroupId, const QString& path)
{
	if (model.IsEmpty())
	{
		return 0;
	}

	//父分组指向不存在的分组时，按顶级处理（避免出现游离节点）
	if (parentId != 0 && findGroup(parentId) == nullptr)
	{
		parentId = 0;
	}

	ModelGroup group;
	group.id = m_nextGroupId++;
	group.name = QString("组 %1").arg(group.id);
	group.visible = true;
	group.showEdge = showEdge;
	group.path = path;
	group.model = model;

	const int newId = group.id;
	const bool wasEmpty = m_groups.isEmpty();
	m_groups.insert(newId, group);

	//层级树只记录 ID，模型数据与属性均通过 ID 从哈希映射获取
	OssJson node;
	node["id"] = static_cast<long>(newId);
	findChildArray(m_groupTree, parentId)->Push(node);

	if (outGroupId != nullptr)
	{
		*outGroupId = newId;
	}

	m_hasBbox = false;
	updateBoundingBox();

	m_needUpload = true;
	if (wasEmpty)
	{
		//首次加载时复位视角，后续追加保持当前视角不跳动
		resetView();
	}
	update();

	emit groupsChanged();
	return newId;
}

ModelGroup* Model3DView::findGroup(int id)
{
	auto it = m_groups.find(id);
	return it != m_groups.end() ? &it.value() : nullptr;
}

const ModelGroup* Model3DView::findGroup(int id) const
{
	auto it = m_groups.constFind(id);
	return it != m_groups.constEnd() ? &it.value() : nullptr;
}

bool Model3DView::wouldCreateCycle(int id, int newParentId) const
{
	if (newParentId == 0)
	{
		return false;
	}
	const OssJson* moving = findTreeNode(m_groupTree, id);
	//新父节点位于移动子树内（含其自身）时会形成环
	return moving == nullptr || treeContains(*moving, newParentId);
}

void Model3DView::writeGroupNode(OssJson& arr, const OssJson& nodes) const
{
	if (nodes.ValueType() != JSON_ARRAY_VAL)
	{
		return;
	}
	for (int i = 0; i < nodes.Size(); ++i)
	{
		const OssJson& source = nodes[i];
		const ModelGroup* group = findGroup(source["id"].asInt());
		if (group == nullptr)
		{
			continue;
		}

		OssJson node;
		node["id"] = static_cast<long>(group->id);
		QByteArray nameUtf8 = group->name.toUtf8();
		node["name"] = nameUtf8.constData();
		node["visible"] = group->visible;
		node["showEdge"] = group->showEdge;
		QByteArray pathUtf8 = group->path.toUtf8();
		node["path"] = pathUtf8.constData();
		writeGroupNode(node["children"], source["children"]);
		arr.Push(node);
	}
}

/**
 * 设置指定分组的属性（visible/showEdge/parentId 为 nullptr 表示不修改该项）
 */
bool Model3DView::setGroupAttribute(int id, const bool* visible, const bool* showEdge
	, const int* parentId, const QString* name)
{
	ModelGroup* target = findGroup(id);
	if (target == nullptr)
	{
		return false;
	}

	//先校验父分组合法性：非法则整体拒绝，不做任何修改
	if (parentId != nullptr && *parentId != 0
		&& (findGroup(*parentId) == nullptr || wouldCreateCycle(id, *parentId)))
	{
		return false;
	}
	const bool parentChanged = parentId != nullptr
		&& findTreeParentId(m_groupTree, id) != *parentId;

	bool changed = false;
	if (visible != nullptr && target->visible != *visible)
	{
		target->visible = *visible;
		changed = true;
	}
	if (showEdge != nullptr && target->showEdge != *showEdge)
	{
		target->showEdge = *showEdge;
		changed = true;
	}
	if (name != nullptr && target->name != *name)
	{
		target->name = *name;
		changed = true;
	}

	if (parentChanged)
	{
		//moveGroup 统一更新界面并发出一次分组变更通知
		return moveGroup(id, *parentId, 0);
	}
	if (changed)
	{
		m_needUpload = true;
		update();
		emit groupsChanged();
	}
	return true;
}

/**
 * 移动 JSON 层级节点：修改父节点，并把整个子树插到同级指定位置
 */
bool Model3DView::moveGroup(int id, int parentId, int beforeId)
{
	OssJson* moving = findTreeNode(m_groupTree, id);
	if (moving == nullptr || findGroup(id) == nullptr)
	{
		return false;
	}

	const int oldParentId = findTreeParentId(m_groupTree, id);
	if (parentId < 0)
	{
		parentId = oldParentId;
	}
	//父分组必须存在且不能成环
	if (parentId != 0 && (findGroup(parentId) == nullptr || wouldCreateCycle(id, parentId)))
	{
		return false;
	}
	if (beforeId == id)
	{
		return true;
	}
	//beforeId 必须是与新父分组同级的分组，否则排到该级最后
	if (beforeId > 0 && (findGroup(beforeId) == nullptr
		|| findTreeParentId(m_groupTree, beforeId) != parentId))
	{
		beforeId = 0;
	}

	OssJson* source = findChildArray(m_groupTree, oldParentId);
	int sourceIndex = -1;
	if (source != nullptr)
	{
		for (int i = 0; i < source->Size(); ++i)
		{
			if ((*source)[i]["id"].asInt() == id)
			{
				sourceIndex = i;
				break;
			}
		}
	}
	if (sourceIndex < 0)
	{
		return false;
	}

	//MoveElement 连续跨层级操作会损坏嵌套节点，改用深复制 + Remove/Push 保证子树完整
	OssJson movingCopy = *moving;
	source->Remove(sourceIndex);

	OssJson* destination = findChildArray(m_groupTree, parentId);
	if (destination == nullptr)
	{
		return false;
	}
	if (beforeId == 0)
	{
		destination->Push(movingCopy);
	}
	else
	{
		//重建目标同级数组，把子树插到 beforeId 之前
		OssJson rebuilt;
		bool inserted = false;
		for (int i = 0; i < destination->Size(); ++i)
		{
			const OssJson& sibling = (*destination)[i];
			if (sibling["id"].asInt() == beforeId)
			{
				rebuilt.Push(movingCopy);
				inserted = true;
			}
			rebuilt.Push(sibling);
		}
		if (!inserted)
		{
			rebuilt.Push(movingCopy);
		}
		*destination = rebuilt;
	}

	m_needUpload = true;
	update();
	emit groupsChanged();
	return true;
}

/**
 * 移除分组：连同其全部子分组一起从层级树与哈希映射中删除
 */
bool Model3DView::removeGroup(int id)
{
	OssJson* node = findTreeNode(m_groupTree, id);
	if (node == nullptr || findGroup(id) == nullptr)
	{
		return false;
	}

	const int parentId = findTreeParentId(m_groupTree, id);
	OssJson* siblings = findChildArray(m_groupTree, parentId);
	if (siblings == nullptr)
	{
		return false;
	}

	//先收集整棵子树的 ID，再删除层级节点，最后清理对应的模型数据
	std::vector<int> removedIds;
	collectTreeNodeIds(*node, removedIds);

	int index = -1;
	for (int i = 0; i < siblings->Size(); ++i)
	{
		if ((*siblings)[i]["id"].asInt() == id)
		{
			index = i;
			break;
		}
	}
	if (index < 0)
	{
		return false;
	}
	siblings->Remove(index);

	for (int removedId : removedIds)
	{
		m_groups.remove(removedId);
	}

	m_hasBbox = false;
	updateBoundingBox();
	m_selection = SelectionInfo();
	m_needUpload = true;
	update();
	emit groupsChanged();
	return true;
}

/**
 * 获取全部分组信息，按层级写入 out["groups"]（每个节点含 children 数组递归嵌套）
 */
void Model3DView::getProjectInfo(OssJson& out) const
{
	out.Clear();
	writeGroupNode(out["groups"], m_groupTree);
}

/**
 * 把所有分组按组名称保存到指定目录：三角面存为 stl，线段/点存为 ply
 */
int Model3DView::saveAllGroups(const QString& dir, QString* errMsg) const
{
	if (dir.isEmpty())
	{
		if (errMsg)
		{
			*errMsg = "save dir is empty";
		}
		return 0;
	}

	QDir outDir(dir);
	if (!outDir.exists() && !outDir.mkpath("."))
	{
		if (errMsg)
		{
			*errMsg = QString("create dir failed:%1").arg(dir);
		}
		return 0;
	}

	int savedCount = 0;
	QStringList usedNames;
	for (const auto& group : m_groups)
	{
		if (group.model.triangles.empty() && group.model.segments.empty() && group.model.points.empty())
		{
			continue;
		}

		//以组名称作为文件名，去掉文件名非法字符；同名分组追加 id 避免互相覆盖
		QString baseName = group.name.trimmed();
		if (baseName.isEmpty())
		{
			baseName = QString("组 %1").arg(group.id);
		}
		baseName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
		if (usedNames.contains(baseName))
		{
			baseName = QString("%1_%2").arg(baseName).arg(group.id);
		}
		usedNames.append(baseName);

		//algorithmBase 的文件接口按 UTF-8 解析路径（不能用 toLocal8Bit，否则中文名打不开）
		if (!group.model.triangles.empty())
		{
			const QString path = outDir.filePath(baseName + ".stl");
			JH::StlFile::saveStlFile(path.toUtf8().constData(), group.model.triangles);
			if (QFileInfo(path).size() > 0)
			{
				++savedCount;
			}
		}
		if (!group.model.segments.empty() || !group.model.points.empty())
		{
			const QString path = outDir.filePath(baseName + ".ply");
			//PlyFile 没有点+线段的合并写接口：有线段时写线段（顶点即端点），否则只写点
			if (!group.model.segments.empty())
			{
				JH::PlyFile::saveToPlyFile(group.model.segments, path.toUtf8().constData());
			}
			else
			{
				JH::PlyFile::saveToPlyFile(group.model.points, path.toUtf8().constData());
			}
			if (QFileInfo(path).size() > 0)
			{
				++savedCount;
			}
		}
	}
	return savedCount;
}

int Model3DWidget::saveAllGroups(const QString& dir, QString* errMsg) const
{
	return m_view != nullptr ? m_view->saveAllGroups(dir, errMsg) : 0;
}

bool Model3DWidget::setGroupAttribute(int id, const bool* visible, const bool* showEdge
	, const int* parentId, const QString* name)
{
	return m_view != nullptr ? m_view->setGroupAttribute(id, visible, showEdge, parentId, name) : false;
}

bool Model3DWidget::moveGroup(int id, int parentId, int beforeId)
{
	return m_view != nullptr ? m_view->moveGroup(id, parentId, beforeId) : false;
}

bool Model3DWidget::removeGroup(int id)
{
	return m_view != nullptr ? m_view->removeGroup(id) : false;
}

void Model3DWidget::getProjectInfo(OssJson& out) const
{
	if (m_view != nullptr)
	{
		m_view->getProjectInfo(out);
	}
}

void Model3DWidget::dragEnterEvent(QDragEnterEvent* event)
{
	if (m_dragEnabled && hasSupportedDropFile(event->mimeData()))
	{
		event->acceptProposedAction();
		return;
	}

	event->ignore();
}

void Model3DWidget::dropEvent(QDropEvent* event)
{
	if (!m_dragEnabled || !hasSupportedDropFile(event->mimeData()))
	{
		event->ignore();
		return;
	}

	if (m_view)
	{
		m_view->loadDroppedFiles(event->mimeData());
	}
	event->acceptProposedAction();
}

/**
 * 过滤内部 GL 容器上的拖拽事件：stl 作为模型，ply 作为线段与点
 */
bool Model3DWidget::eventFilter(QObject* watched, QEvent* event)
{
	//未开启拖拽时完全忽略拖放事件
	if (watched == m_container && m_dragEnabled)
	{
		if (event->type() == QEvent::DragEnter)
		{
			QDragEnterEvent* dragEvent = static_cast<QDragEnterEvent*>(event);
			if (hasSupportedDropFile(dragEvent->mimeData()))
			{
				dragEvent->acceptProposedAction();
				return true;
			}
		}
		else if (event->type() == QEvent::DragMove)
		{
			QDragMoveEvent* dragEvent = static_cast<QDragMoveEvent*>(event);
			if (hasSupportedDropFile(dragEvent->mimeData()))
			{
				dragEvent->acceptProposedAction();
				return true;
			}
		}
		else if (event->type() == QEvent::Drop)
		{
			QDropEvent* dropEvent = static_cast<QDropEvent*>(event);
			if (hasSupportedDropFile(dropEvent->mimeData()))
			{
				if (m_view)
				{
					m_view->loadDroppedFiles(dropEvent->mimeData());
				}
				dropEvent->acceptProposedAction();
				return true;
			}
		}
	}

	return QWidget::eventFilter(watched, event);
}
