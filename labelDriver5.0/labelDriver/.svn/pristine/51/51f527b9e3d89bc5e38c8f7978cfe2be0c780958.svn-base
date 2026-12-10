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

bool Model3DWidget::loadModel(const QString& filePath, QString* errMsg)
{
	return m_view ? m_view->loadModel(filePath, errMsg) : false;
}

bool Model3DWidget::appendSegments(const QString& filePath, QString* errMsg)
{
	return m_view ? m_view->appendSegments(filePath, errMsg) : false;
}

void Model3DWidget::clearAll()
{
	if (m_view)
	{
		m_view->clearAll();
	}
}

void Model3DView::getModel(std::vector<ld::Triangle3D>& triangles
	, std::vector<ld::LineSegment>& segments
	, std::vector<ld::Point3D>& points) const
{
	triangles = m_triangles;
	segments = m_segments;
	points = m_points;
}

bool Model3DWidget::getModel(std::vector<ld::Triangle3D>& triangles
	, std::vector<ld::LineSegment>& segments
	, std::vector<ld::Point3D>& points) const
{
	if (m_view == nullptr)
	{
		return false;
	}

	m_view->getModel(triangles, segments, points);
	return true;
}

bool Model3DView::setModel(const std::vector<ld::Triangle3D>& triangles
	, const std::vector<ld::LineSegment>& segments
	, const std::vector<ld::Point3D>& points)
{
	if (triangles.empty() && segments.empty() && points.empty())
	{
		return false;
	}

	m_triangles = triangles;
	m_segments = segments;
	m_points = points;

	m_hasBbox = false;
	updateBoundingBox();

	m_needUpload = true;
	resetView();
	update();
	return true;
}

bool Model3DWidget::setModel(const std::vector<ld::Triangle3D>& triangles
	, const std::vector<ld::LineSegment>& segments
	, const std::vector<ld::Point3D>& points)
{
	if (m_view == nullptr)
	{
		return false;
	}

	return m_view->setModel(triangles, segments, points);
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

bool Model3DView::loadModel(const QString& filePath, QString* errMsg)
{
	std::vector<ld::Triangle3D> triangles;
	QByteArray path = filePath.toLocal8Bit();
	int count = ld::StlFile::openStlFile(path.constData(), triangles);
	if (count <= 0 || triangles.empty())
	{
		if (errMsg)
		{
			*errMsg = QString("Failed to read stl file:%1").arg(filePath);
		}
		return false;
	}

	m_triangles.swap(triangles);

	m_hasBbox = false;
	updateBoundingBox();

	m_needUpload = true;
	resetView();
	update();
	return true;
}

bool Model3DView::appendSegments(const QString& filePath, QString* errMsg)
{
	QByteArray path = filePath.toLocal8Bit();

	std::vector<ld::Point3D> points;
	std::vector<ld::LineSegment> segments;
	ld::PlyFile::readPlyFile(path.constData(), points, segments);

	if (points.empty() && segments.empty())
	{
		if (errMsg)
		{
			*errMsg = QString("Failed to read ply file:%1").arg(filePath);
		}
		return false;
	}

	m_points.insert(m_points.end(), points.begin(), points.end());
	m_segments.insert(m_segments.end(), segments.begin(), segments.end());

	updateBoundingBox();

	m_needUpload = true;
	update();
	return true;
}

void Model3DView::clearAll()
{
	//DeviceDeinit 等可能来自非 UI 线程，QWidget 操作必须回到所属线程执行
	if (QThread::currentThread() != thread())
	{
		QMetaObject::invokeMethod(this, [this]() { clearAll(); }, Qt::QueuedConnection);
		return;
	}

	m_triangles.clear();
	m_segments.clear();
	m_points.clear();
	m_hasBbox = false;
	m_selection = SelectionInfo();
	m_needUpload = true;
	update();
}

void Model3DView::setShowModelEdges(bool show)
{
	m_showModelEdges = show;
	update();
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
	auto addPoint = [this](const ld::Point3D& pt)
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

	for (size_t i = 0; i < m_triangles.size(); ++i)
	{
		addPoint(m_triangles[i].m_pointA);
		addPoint(m_triangles[i].m_pointB);
		addPoint(m_triangles[i].m_pointC);
	}

	for (size_t i = 0; i < m_segments.size(); ++i)
	{
		addPoint(m_segments[i].m_pointA);
		addPoint(m_segments[i].m_pointB);
	}

	for (size_t i = 0; i < m_points.size(); ++i)
	{
		addPoint(m_points[i]);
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

	// 三角面模型
	if (!m_triangles.empty())
	{
		std::vector<float> positions;
		std::vector<float> normals;
		positions.reserve(m_triangles.size() * 9);
		normals.reserve(m_triangles.size() * 9);

		for (size_t i = 0; i < m_triangles.size(); ++i)
		{
			const ld::Triangle3D& triangle = m_triangles[i];
			for (int k = 0; k < 3; ++k)
			{
				positions.push_back(static_cast<float>(triangle.m_points[k].x));
				positions.push_back(static_cast<float>(triangle.m_points[k].y));
				positions.push_back(static_cast<float>(triangle.m_points[k].z));
			}

			ld::Point3D normal = triangle.m_normal;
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
	if (!m_segments.empty())
	{
		std::vector<float> positions;
		positions.reserve(m_segments.size() * 6);

		for (size_t i = 0; i < m_segments.size(); ++i)
		{
			const ld::LineSegment& segment = m_segments[i];
			positions.push_back(static_cast<float>(segment.m_pointA.x));
			positions.push_back(static_cast<float>(segment.m_pointA.y));
			positions.push_back(static_cast<float>(segment.m_pointA.z));
			positions.push_back(static_cast<float>(segment.m_pointB.x));
			positions.push_back(static_cast<float>(segment.m_pointB.y));
			positions.push_back(static_cast<float>(segment.m_pointB.z));
		}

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
		m_lineVbo.allocate(positions.data(), static_cast<int>(positions.size() * sizeof(float)));
		m_funcs->glEnableVertexAttribArray(0);
		m_funcs->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

		m_lineVao.release();
	}

	// 点
	if (!m_points.empty())
	{
		std::vector<float> positions;
		positions.reserve(m_points.size() * 3);

		for (size_t i = 0; i < m_points.size(); ++i)
		{
			positions.push_back(static_cast<float>(m_points[i].x));
			positions.push_back(static_cast<float>(m_points[i].y));
			positions.push_back(static_cast<float>(m_points[i].z));
		}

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
		m_pointVbo.allocate(positions.data(), static_cast<int>(positions.size() * sizeof(float)));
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
	if (m_triangles.empty())
	{
		releaseBuffer(m_modelPosVbo);
		releaseBuffer(m_modelNormalVbo);
	}
	if (m_segments.empty())
	{
		releaseBuffer(m_lineVbo);
	}
	if (m_points.empty())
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

	// 三角面模型
	if (!m_triangles.empty())
	{
		m_funcs->glEnable(GL_POLYGON_OFFSET_FILL);
		m_funcs->glPolygonOffset(1.0f, 1.0f);
		m_modelProgram.bind();
		m_modelProgram.setUniformValue("uMVP", mvp);
		m_modelProgram.setUniformValue("uModel", m_trackball.matrix());
		m_modelProgram.setUniformValue("uColor", QVector3D(0.62f, 0.66f, 0.74f));
		m_modelVao.bind();
		m_funcs->glDrawArrays(GL_TRIANGLES, 0, static_cast<int>(m_triangles.size() * 3));
		m_modelVao.release();
		m_modelProgram.release();
		m_funcs->glDisable(GL_POLYGON_OFFSET_FILL);

		// 模型边线（仅三角面模型，单独加载的线段不受影响）
		if (m_showModelEdges)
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
			m_funcs->glDrawArrays(GL_TRIANGLES, 0, static_cast<int>(m_triangles.size() * 3));
			m_modelVao.release();
			if (m_polygonMode)
			{
				m_polygonMode(GL_FRONT_AND_BACK, GL_FILL);
			}
			m_simpleProgram.release();
		}
	}

	// 线段
	if (!m_segments.empty())
	{
		m_simpleProgram.bind();
		m_simpleProgram.setUniformValue("uMVP", mvp);
		m_simpleProgram.setUniformValue("uColor", QVector4D(1.0f, 0.82f, 0.15f, 1.0f));
		m_simpleProgram.setUniformValue("uPointSize", 1.0f);
		m_funcs->glLineWidth(1.5f);
		m_lineVao.bind();
		m_funcs->glDrawArrays(GL_LINES, 0, static_cast<int>(m_segments.size() * 2));
		m_lineVao.release();
		m_simpleProgram.release();
	}

	// 点
	if (!m_points.empty())
	{
		m_simpleProgram.bind();
		m_simpleProgram.setUniformValue("uMVP", mvp);
		m_simpleProgram.setUniformValue("uColor", QVector4D(0.20f, 0.90f, 1.0f, 1.0f));
		m_simpleProgram.setUniformValue("uPointSize", 4.0f);
		m_pointVao.bind();
		m_funcs->glDrawArrays(GL_POINTS, 0, static_cast<int>(m_points.size()));
		m_pointVao.release();
		m_simpleProgram.release();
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
	if ((m_triangles.empty() && m_points.empty()) || width() <= 0 || height() <= 0)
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
	int bestTriangle = -1;
	int bestPointIndex = -1;

	//面片候选：射线与三角面求交
	for (size_t i = 0; i < m_triangles.size(); ++i)
	{
		const ld::Triangle3D& triangle = m_triangles[i];
		QVector3D v0(static_cast<float>(triangle.m_pointA.x), static_cast<float>(triangle.m_pointA.y), static_cast<float>(triangle.m_pointA.z));
		QVector3D v1(static_cast<float>(triangle.m_pointB.x), static_cast<float>(triangle.m_pointB.y), static_cast<float>(triangle.m_pointB.z));
		QVector3D v2(static_cast<float>(triangle.m_pointC.x), static_cast<float>(triangle.m_pointC.y), static_cast<float>(triangle.m_pointC.z));

		float t = 0.0f;
		if (rayTriangle(nearPoint, rayDir, v0, v1, v2, t) && t < bestT)
		{
			bestT = t;
			bestTriangle = static_cast<int>(i);
			bestPointIndex = -1;
		}
	}

	//点候选：屏幕距离阈值内的点，按其沿射线的深度参与比较
	const float kPointPickRadius = 6.0f;	//像素
	for (size_t i = 0; i < m_points.size(); ++i)
	{
		const ld::Point3D& pt = m_points[i];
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
		bestPointIndex = static_cast<int>(i);
		bestTriangle = -1;
	}

	if (bestPointIndex >= 0)
	{
		const ld::Point3D& pt = m_points[bestPointIndex];
		point = QVector3D(static_cast<float>(pt.x), static_cast<float>(pt.y), static_cast<float>(pt.z));
		if (selection)
		{
			selection->valid = true;
			selection->isPoint = true;
			selection->point = point;
		}
		return true;
	}

	if (bestTriangle >= 0)
	{
		//双击命中面片时，以该面片的重心作为对齐点，使整个面片居中到原点
		const ld::Triangle3D& triangle = m_triangles[bestTriangle];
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
