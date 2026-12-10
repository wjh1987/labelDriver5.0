#pragma once

#include <QVector3D>
#include <QQuaternion>
#include <QMatrix4x4>
#include <QPoint>
#include <Qt>

/**
 * MeshLab/vcglib Trackball 交互算法的 Qt 移植。
 *
 * 算法来源（GPL）：
 *   vcglib wrap/gui/trackball.h/.cpp
 *   vcglib wrap/gui/trackmode.h/.cpp   (SphereMode/PanMode/ScaleMode/ZMode)
 *   vcglib wrap/gui/trackutils.h       (HitSphere/HitViewPlane/HitHyper)
 *   meshlab src/meshlab/glarea.cpp     (固定相机、模型归一化)
 *
 * 与 MeshLab 一致的要点：
 *   - 相机固定不动，鼠标操作改变的是模型变换 track
 *   - 旋转为绝对旋转：以按下时的 last_track 为基准，避免增量累积误差
 *   - 轨迹球由球面 + 旋转双曲面组成，按视线夹角 45° 切换
 */
class MeshLabTrackball
{
public:
	enum class Mode { None, Sphere, Pan, Scale, Z };

	MeshLabTrackball();

	void reset();

	//视口与固定相机（fov 默认 60，与 MeshLab fovDefault 一致）
	void setViewport(int width, int height);
	float cameraDistance() const;

	//轨迹球球心/半径（trackball 空间）
	QVector3D center = QVector3D(0.0f, 0.0f, 0.0f);
	float radius = 1.0f;

	//track 变换
	QQuaternion rot;
	QVector3D tra;
	float sca = 1.0f;

	//T(center) * S(sca) * R(rot) * T(tra) * T(-center)，同 Trackball::Apply
	QMatrix4x4 matrix() const;

	void mouseDown(const QPoint& pos, Qt::MouseButton button, Qt::KeyboardModifiers modifiers);
	void mouseMove(const QPoint& pos);
	void mouseUp(Qt::MouseButton button, Qt::KeyboardModifiers modifiers);
	void mouseWheel(float notch);

	Mode mode() const { return m_mode; }

private:
	QVector3D viewPoint() const;
	void viewRayFromWindow(const QPoint& pos, QVector3D& origin, QVector3D& dir) const;
	QVector3D hitViewPlane(const QPoint& pos) const;
	QVector3D hitSphere(const QPoint& pos) const;
	bool hitHyperbolic(const QVector3D& hitOnPlane, QVector3D& hit) const;
	void translate(const QVector3D& tr);

	int m_width = 1;
	int m_height = 1;
	float m_fov = 60.0f;

	Mode m_mode = Mode::None;
	QPoint m_lastPoint;
	QQuaternion m_lastRot;
	QVector3D m_lastTra;
	float m_lastSca = 1.0f;
};
