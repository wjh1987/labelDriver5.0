#ifndef	LINESEGMENT_H
#define LINESEGMENT_H

#include "ossLib.h"
#include "algorithmBase.h"
#include "point2d.h"
#include "point3d.h"
#include "line.h"
#include "algorithmBase/bvhTree.h"

namespace ld
{
	//线段
	class LineSegment
	{
	public:
		LineSegment();
		LineSegment(const LineSegment& other);

		/**
		 *		通过点向式构建直线
		 * *@bDirection		如果是点向式，则为true,两点式则为false
		 */
		LineSegment(const ld::Point2D& pointA, const ld::Point2D& PointB);

		/**
		 *		通过点向式构建直线
		 * *@bDirection		如果是点向式，则为true,两点式则为false
		 */
		LineSegment(const ld::Point3D& pointA, const ld::Point3D& PointB);

		~LineSegment();

		/**
		 *		设置线段的端点
		 */
		void setSegment(const ld::Point2D& pointA, const ld::Point2D& PointB);
		void setSegment(const ld::Point3D& pointA, const ld::Point3D& PointB);

		/**
		 *		获取线段方向
		 *@return		返回B-A的向量（非单位向量）
		 */
		ld::Point3D direction() const;

		/**
		 *		计算两条直线的交点
		 *@return		
		 */
		IntersectionType getIntersection(const LineSegment& line,double precision, OUT ld::Point2D& intersectionPt) const;

		/** 
		 *		获取两个线段的交点
		 *@return		不相交返回 INTERSECTION_NONE
		 *				与一个顶点相交 返回 INTERSECTION_WITH_POINT
		 *				如果平行，且有重叠返回 INTERSECTION_COUNTLESS
		 *						  如果顶点相同返回 INTERSECTION_WITH_POINT
		 *				如果相交在线段内部，返回 INTERSECTION_WITH_INNER
		 */
		IntersectionType getIntersection(const LineSegment& segment,double precision, OUT ld::Point3D& intersectionPt) const;
		IntersectionType getIntersection(const ld::Line& line,double precision, OUT ld::Point3D& intersectionPt) const;
		IntersectionType getIntersectionOfLine(const LineSegment& segment,double precision, OUT ld::Point3D& intersectionPt) const;

		/**
		 *		判断点是否在线段内
		 *@return	参考IntersectionType定义
		 */
		IntersectionType isInSegment(const ld::Point2D& pt,double precision)const;
		IntersectionType isInSegment(const ld::Point3D& pt, double precision)const;

		bool isInLine(const ld::Point2D& pt)const;
		bool isInLine(const ld::Point3D& pt)const;

		/**
		 *		判断是否共线
		 */
		bool isCollinear(const ld::LineSegment& other) const;

		/**
		 *		判断是否相邻的共线adjacent collinear
		 */
		bool isAdjacentCollinear(const ld::LineSegment& other) const;

		/**
		 *		判断到直线上最近的点是否在线段内
		 */
		bool isInSegmentOfNearestPoint(const Point3D& pt,double precision) const;

		/**
		 *		判断是否相交
		 */
		IntersectionType isIntersection(const ld::LineSegment& other,double precision) const;

		/**
		 *		判断是否为本线段
		 */
		bool isThisSegment(const Point3D& ptA, const Point3D& ptB, double precision) const;

		/**
		 *		对线段进行旋转平移
		 */
		void transform(const ld::Matrix4x4& pose);
		void translation(const ld::Point3D& offset);

		/**
		 *		通过X轴排序	
		 */
		void sortByX();
		void sortByY();
		void sortByZ();

		/**
		 *		根据X坐标获取当前的点
		 */
		bool getPointByX(double x,OUT ld::Point3D& pt) const;
		bool getPointByY(double y, OUT ld::Point3D& pt) const;
		bool getPointByZ(double z, OUT ld::Point3D& pt) const;

		ld::Point3D getPointByX(double x) const;
		ld::Point3D getPointByY(double y) const;
		ld::Point3D getPointByZ(double z) const;

		/**
		 *		获取点到线断的距离
		 *@return	返回点到线的距离，带有正负号
		 *			到线段的距离会判断垂直点在线段内还是线段内，
		 *			如果在线段内，则与到直线的距离一致
		 *			如果在线段外，则取两个端点到该点的距离中取最小的一个。
		 */
		double getPointToSegmentDistance(const Point3D& pt)const;
		double getPointToSegmentDistance(double x, double y, double z) const;

		double getPointToLineDistance(const Point3D& pt)const;
		double getPointToLineDistance(double x, double y, double z) const;

		double lineToLineDistance(ld::LineSegment segment) const;
		double lineToLineDistance(ld::Line line) const;

		/**
		 *		获取直线上的一点A,使得AP垂直于直线(过直线外一点作已知直线的垂线)
		 */
		ld::Point3D getPerpendicularPoint(const ld::Point3D& P) const;
		bool getPerpendicularPoint(const ld::Point3D& P, ld::Point3D& perpendicularPoint) const;

		/**
		 *		获取在直线上最近的一个点 nearest point on the line
		 */
		ld::Point3D getNearestPointOnLine(const Point3D&pt) const;

		/**
		 *		获取线段的中心点
		 */
		ld::Point3D getCenter() const;

		

		/**
		 *		获取线段的长度
		 */
		double mold();

		/**
		 *		计算XY轴的距离 
		 */
		double moldXY();

		/**
		 *		调换两个顶点
		 */
		void swapVertices();

		ld::LineSegment& operator =(const ld::LineSegment& other);

		/**
		 *		合并线段
		 */
		static int combineSegments(IN OUT std::vector<ld::LineSegment>& segments);

		/**
		 *		获取外包围盒
		 */
		void getAabbBox( OUT ld::Point3D& leftTop, OUT ld::Point3D& rightBottom);
		void getAabbBox(ld::BvhBox<double, 3>& box);
		static bool getAabbBox(const std::vector<ld::LineSegment>& segments
			, OUT ld::Point3D& leftTop, OUT ld::Point3D& rightBottom);
		static ld::BvhBox<double, 3> getAabbBox(const std::vector<ld::LineSegment>& segments);

		/**
		 *		清空重置顶点
		 */
		void reset();
	public:

		union
		{
			ld::Point3D	m_points[2];
			struct
			{
				ld::Point3D		m_pointA;
				ld::Point3D		m_pointB;
			};
		};
	};
}

// 重载 << 运算符
std::ostream& operator<<(std::ostream& os, const ld::LineSegment& line);

#endif // LINESEGMENT_H
