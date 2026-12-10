#ifndef	PLANE_H
#define PLANE_H
#include "ossLib.h"
#include "algorithmBase.h"
#include "point3d.h"
#include "line.h"
#include "lineSegment.h"

namespace ld
{
	class Plane3D
	{
	public:
		Plane3D();
		Plane3D(const Plane3D& other);

		/**
		 *		点法式构建平面
		 */
		Plane3D(const ld::Point3D& pt, const ld::Point3D& normal);
		Plane3D(const ld::Point3D& pt1, const ld::Point3D& pt2,const ld::Point3D& pt3);
		Plane3D(double a,double b,double c,double d);

		/**
		 *		设置平面
		 */
		void setPlane(const ld::Point3D& pt, const ld::Point3D& normal);
		void setPlane(const ld::Point3D& pt1, const ld::Point3D& pt2, const ld::Point3D& pt3);
		void setPlane(double a, double b, double c, double d);

		/**
		 *		拟合平面
		 *@return  拟合OK返回true
		 *
		 *平面方程:ax + by + cz + d = 0
		 */
		bool fitPlane(const std::vector<ld::Point3D>& points);
		bool fitPlane(const ld::Point3D* points, int pointNum);

		/**
		 *		获取平面的法线
		 */
		ld::Point3D	getPlaneNormal() const;

		/**
		 *		获取平面的法线
		 */
		ld::Point3D	getNormal() const;

		/**
		 *		获取点到平面的距离
		 *@return 返回点到平面的距离，包含正负
		 */
		double getPointToPlaneDistance(const ld::Point3D& pt) const;
		double getPointToPlaneDistance(double x,double y,double z) const;

		/**
		 *		将点法式转换为一般式
		 */
		bool pointNormalToGeneralForm(const ld::Point3D& point, const ld::Point3D& normal);

		/**
		 *		获取线与面的交点
		 */
		bool getIntersectionOfLine(const ld::Line& line,OUT ld::Point3D& pt) const;

		/**
		 *		获取与线段的交点
		 *@return	参考TriangleIntersectionType的定义
		 *			如果线段与平面平行，并且有个端点在平面上，则返回INTERSECTION_COUNTLESS
		 *					否在返回INTERSECTION_NONE
		 *			如果不平行，线与平面的交点在线段上
		 *					如果交点是端点，则返回INTERSECTION_WITH_POINT
		 *					如果交点在线段内则返回INTERSECTION_WITH_EDGE
		 *				交点不在线段内，则返回INTERSECTION_NONE
		 */
		IntersectionType getIntersectionOfLineSegment(const ld::LineSegment& segment,double precision
				, OUT ld::Point3D& pt) const;

		/**
		 *		根据YZ获取X值
		 */
		bool getXValue(double y,double z,double& x) const;

		/**
		 *		根据XZ获取Y值
		 */
		bool getYValue(double x,double z, double& y) const;

		/**
		 *		根据XY获取Z值
		 */
		bool getZValue(double x,double y, double& z) const;

		bool getPointByXY(double x, double y, ld::Point3D& pt) const;
		bool getPointByXZ(double x, double z, ld::Point3D& pt) const;
		bool getPointByYZ(double y, double z, ld::Point3D& pt) const;

		/**
		 *		判断点是否在平面上
		 */
		bool isInPlane(const ld::Point3D& pt,double precision) const;

		/**
		 *		获取平面上的任意一个点
		 */
		ld::Point3D getPlanePoint() const;
		
	public:
		//平面的一般方程ax+by+cz+d=0
		double	m_a = 0;
		double	m_b = 0;
		double	m_c = 0;
		double	m_d = 0;
	};
}

// 重载 << 运算符
std::ostream& operator<<(std::ostream& os, const ld::Plane3D& plane);

#endif // ELLIPSEFITTING_H
