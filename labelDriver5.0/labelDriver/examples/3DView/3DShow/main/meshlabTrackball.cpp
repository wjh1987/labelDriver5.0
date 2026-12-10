#include "meshlabTrackball.h"
#include <QtMath>
#include <cmath>

MeshLabTrackball::MeshLabTrackball()
{
	reset();
}

void MeshLabTrackball::reset()
{
	rot = QQuaternion();
	tra = QVector3D(0.0f, 0.0f, 0.0f);
	sca = 1.0f;
	m_mode = Mode::None;
}

void MeshLabTrackball::setViewport(int width, int height)
{
	m_width = qMax(1, width);
	m_height = qMax(1, height);
}

float MeshLabTrackball::cameraDistance() const
{
	//MeshLab: cameraDist = viewRatio / tan(fov/2)，viewRatio = 1.75
	return 1.75f / qTan(qDegreesToRadians(m_fov * 0.5f));
}

QVector3D MeshLabTrackball::viewPoint() const
{
	//gluLookAt(0, 0, cameraDist, 0, 0, 0, 0, 1, 0)
	return QVector3D(0.0f, 0.0f, cameraDistance());
}

QMatrix4x4 MeshLabTrackball::matrix() const
{
	QMatrix4x4 m;
	m.translate(center);
	m.scale(sca);
	m.rotate(rot);
	m.translate(tra);
	m.translate(-center);
	return m;
}

void MeshLabTrackball::viewRayFromWindow(const QPoint& pos, QVector3D& origin, QVector3D& dir) const
{
	//Qt 的 y 向下，vcg/OpenGL 窗口坐标 y 向上
	float aspect = static_cast<float>(m_width) / static_cast<float>(m_height);
	float tanHalf = qTan(qDegreesToRadians(m_fov * 0.5f));

	float nx = 2.0f * pos.x() / m_width - 1.0f;
	float ny = 1.0f - 2.0f * pos.y() / m_height;

	//相机无旋转，视图空间方向即世界方向
	origin = viewPoint();
	dir = QVector3D(nx * tanHalf * aspect, ny * tanHalf, -1.0f).normalized();
}

QVector3D MeshLabTrackball::hitViewPlane(const QPoint& pos) const
{
	//过 center、垂直于视线的平面（GetViewPlane）
	QVector3D origin, dir;
	viewRayFromWindow(pos, origin, dir);

	QVector3D normal = (viewPoint() - center).normalized();
	float denom = QVector3D::dotProduct(dir, normal);
	if (qAbs(denom) < 1e-8f)
	{
		return center;
	}

	float t = QVector3D::dotProduct(center - origin, normal) / denom;
	return origin + dir * t;
}

bool MeshLabTrackball::hitHyperbolic(const QVector3D& hitOnPlane, QVector3D& hit) const
{
	//trackutils.h HitHyper：旋转双曲面 y = (r^2/2) / x
	float hitplaney = (hitOnPlane - center).length();
	if (hitplaney < 1e-8f)
	{
		return false;
	}
	float viewpointx = (viewPoint() - center).length();

	float a = hitplaney / viewpointx;
	float b = -hitplaney;
	float c = radius * radius / 2.0f;
	float delta = b * b - 4.0f * a * c;
	if (delta <= 0.0f)
	{
		return false;
	}

	//始终取较小的解
	float xval = (-b - qSqrt(delta)) / (2.0f * a);
	float yval = c / xval;

	QVector3D dirRadial = (hitOnPlane - center).normalized();
	QVector3D dirView = (viewPoint() - center).normalized();
	hit = center + dirRadial * yval + dirView * xval;
	return true;
}

QVector3D MeshLabTrackball::hitSphere(const QPoint& pos) const
{
	//trackutils.h HitSphere：射线与球/双曲面求交
	QVector3D origin, dir;
	viewRayFromWindow(pos, origin, dir);

	//球求交，取离视点最近的交点
	QVector3D oc = origin - center;
	float b = QVector3D::dotProduct(oc, dir);
	float c = QVector3D::dotProduct(oc, oc) - radius * radius;
	float delta = b * b - c;

	bool resSp = (delta >= 0.0f);
	QVector3D sphereHit;
	if (resSp)
	{
		float sq = qSqrt(delta);
		float t = -b - sq;
		if (t < 0.0f)
		{
			t = -b + sq;
		}
		sphereHit = origin + dir * t;
	}

	QVector3D planeHit = hitViewPlane(pos);
	QVector3D hyperHit;
	bool resHp = hitHyperbolic(planeHit, hyperHit);

	if (!resSp && !resHp)
	{
		//退化情况：取射线上离球心最近的点
		float t = QVector3D::dotProduct(center - origin, dir);
		return origin + dir * t;
	}
	if (resSp && !resHp)
	{
		return sphereHit;
	}
	if (!resSp && resHp)
	{
		return hyperHit;
	}

	//两者都命中时按视线夹角选择
	QVector3D v0 = (viewPoint() - center).normalized();
	QVector3D v1 = (sphereHit - center).normalized();
	float dot = qBound(-1.0f, QVector3D::dotProduct(v0, v1), 1.0f);
	float angleDeg = qRadiansToDegrees(qAcos(dot));

	return angleDeg < 45.0f ? sphereHit : hyperHit;
}

void MeshLabTrackball::translate(const QVector3D& tr)
{
	//Trackball::Translate：tra = last_track.tra + rot^-1 * tr / sca
	tra = m_lastTra + m_lastRot.inverted().rotatedVector(tr) / m_lastSca;
}

void MeshLabTrackball::mouseDown(const QPoint& pos, Qt::MouseButton button, Qt::KeyboardModifiers modifiers)
{
	m_lastPoint = pos;
	m_lastRot = rot;
	m_lastTra = tra;
	m_lastSca = sca;

	//setDefaultMapping：
	//LEFT -> Sphere，MIDDLE/CTRL+LEFT -> Pan，SHIFT+LEFT/WHEEL -> Scale，ALT+LEFT -> Z
	if (button == Qt::MiddleButton || (button == Qt::LeftButton && (modifiers & Qt::ControlModifier)))
	{
		m_mode = Mode::Pan;
	}
	else if (button == Qt::LeftButton && (modifiers & Qt::ShiftModifier))
	{
		m_mode = Mode::Scale;
	}
	else if (button == Qt::LeftButton && (modifiers & Qt::AltModifier))
	{
		m_mode = Mode::Z;
	}
	else if (button == Qt::LeftButton)
	{
		m_mode = Mode::Sphere;
	}
	else
	{
		m_mode = Mode::None;
	}
}

void MeshLabTrackball::mouseMove(const QPoint& pos)
{
	switch (m_mode)
	{
	case Mode::Sphere:
	{
		//SphereMode::Apply：基于按下时的 last_track 计算绝对旋转
		QVector3D hitOld = hitSphere(m_lastPoint);
		QVector3D hitNew = hitSphere(pos);

		QVector3D axis = QVector3D::crossProduct(hitNew - center, hitOld - center);
		if (axis.lengthSquared() < 1e-12f)
		{
			break;
		}
		axis.normalize();

		QVector3D v0 = (hitNew - center).normalized();
		QVector3D v1 = (hitOld - center).normalized();
		float dot = qBound(-1.0f, QVector3D::dotProduct(v0, v1), 1.0f);
		float angleRad = qAcos(dot);

		float phi = qMax(angleRad, (hitNew - hitOld).length() / radius);

		rot = QQuaternion::fromAxisAndAngle(axis, -qRadiansToDegrees(phi)) * m_lastRot;
		rot.normalize();
		break;
	}
	case Mode::Pan:
	{
		QVector3D hitOld = hitViewPlane(m_lastPoint);
		QVector3D hitNew = hitViewPlane(pos);
		translate(hitNew - hitOld);
		break;
	}
	case Mode::Scale:
	{
		//getDeltaY：vcg 窗口 y 向上，对应 Qt 的 last.y - new.y
		float deltaY = static_cast<float>(m_lastPoint.y() - pos.y()) / m_height;
		sca = m_lastSca * std::pow(3.0f, -deltaY);
		break;
	}
	case Mode::Z:
	{
		float deltaY = static_cast<float>(m_lastPoint.y() - pos.y()) / m_height;
		QVector3D dir = (viewPoint() - center).normalized();
		translate(dir * (-2.0f * deltaY));
		break;
	}
	default:
		break;
	}
}

void MeshLabTrackball::mouseUp(Qt::MouseButton button, Qt::KeyboardModifiers modifiers)
{
	Q_UNUSED(button);
	Q_UNUSED(modifiers);
	m_mode = Mode::None;
}

void MeshLabTrackball::mouseWheel(float notch)
{
	//ScaleMode::Apply(WheelNotch)：sca *= pow(1.2, notch)，滚轮向上放大
	sca *= std::pow(1.2f, notch);
}
