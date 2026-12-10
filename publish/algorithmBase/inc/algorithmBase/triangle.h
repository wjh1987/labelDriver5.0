#ifndef	TRIANGLE_H
#define TRIANGLE_H
#include "ossLib.h"
#include "algorithmBase.h"
#include "algorithmBase/bvhTree.h"
#include "point3d.h"
#include "line.h"
#include "lineSegment.h"
#include "plane.h"

namespace ld
{
	class Triangle2D
	{
	public:
		Triangle2D();
		Triangle2D(const Triangle2D& other);

		/**
		 *		点法式构建平面
		 */
		Triangle2D(const ld::Point2D& pointA, const ld::Point2D& pointB, const ld::Point2D& pointC);

		/**
		 *		计算面积
		 */
		double area() const;

		/**
		 *		通过面积判断指定的点是否在三角形内部
		 */
		bool IsInTriangleByArea(const ld::Point2D& pointP) const;

		/**
		 *		通过侧边关系判断是否在三角形内部
		 */
		bool IsInTriangleBySide(const ld::Point2D& pointP) const;

		/**
		 *		通过向量法判断是否在三角形内部
		 */
		bool IsInTriangleByVector(const ld::Point2D& pointP) const;

		/**
		 *		获取三条边的边长
		 */
		void getSideLength(std::vector<double>& sideLength) const;

		

		/**
		 *		获取三角形顶点
		 */
		const ld::Point2D* points() const;
		ld::Point2D* points();

		/**
		 *		通过坐标排序
		 */
		void sortByX();
		void sortByY();

		/**
		 *		顺时针排序
		 */
		void sortByClockwise(bool anticlockwise = false);

		

		/**
		 *		清空
		 */
		void reset();

		/**
		 *	重叠面积
		 */
		double getOverlappingArea(const Triangle2D& other) const;

	public:
		union
		{
			struct
			{
				ld::Point2D	m_pointA;
				ld::Point2D	m_pointB;
				ld::Point2D	m_pointC;
			};
			ld::Point2D		m_points[3];
		};
		
	};

	class Triangle3D
	{
	public:
		Triangle3D();
		Triangle3D(const Triangle3D& other);

		/**
		 *		点法式构建平面
		 */
		Triangle3D(const ld::Point3D& pointA, const ld::Point3D& pointB, const ld::Point3D& pointC);
		Triangle3D(const ld::Point3D& pointA, const ld::Point3D& pointB, const ld::Point3D& pointC
			,const ld::Point3D& normal
		);

		/**
		 *		获取三角形所在平面的法线
		 */
		ld::Point3D calcNormal() const;
		static ld::Point3D calcNormal(const ld::Point3D& ptA, const ld::Point3D& ptB, const ld::Point3D& ptC);

		/**
		 *		获取三个顶点
		 */
		const ld::Point3D* points() const;
		ld::Point3D* points();

		const ld::Point3D& vertex(int index) const;

		/**
		 *		获取三角形的法线
		 */
		const ld::Point3D& normal() const;
		void setNormal(const ld::Point3D& normal);

		/**
		 *	通过顶点的顺序设置法线
		 */
		void setNormalByVertex();

		/**
		 *		通过参考发现设置当前法线
		 */
		void setNormalByReference(const ld::Point3D& referenceNormal);

		/**
		 *		设置三角形信息
		 */
		void setTriangle(const ld::Point3D& ptA, const ld::Point3D& ptB, const ld::Point3D& ptC
			, const ld::Point3D& normal);
		void setTriangle(const ld::Point3D& ptA, const ld::Point3D& ptB, const ld::Point3D& ptC);

		/**
		 *		通过坐标排序
		 */
		void sortByX();
		void sortByY();
		void sortByZ();
		
		/**
		 *		通过法线排序
		 *@anticlockwise		
		 */
		void sortByNormal(bool anticlockwise = false);

		/**
		 *		根据原来的法线调整法线
		 */
		void adjustNormal();

		/**
		 *		对线段进行旋转平移
		 */
		void transform(const ld::Matrix4x4& pose);

		/**
		 *		对三角形进行平移
		 */
		void translation(const ld::Point3D& offset);


		ld::Triangle3D& operator=(const ld::Triangle3D& other);

		/**
		 *		判断当前三角形是否为一个空点
		 */
		bool isZero()const;

		/**
		 *		判断当前点是否为三角形顶点triangle vertex
		 *@return		是则返回顶点序号
		 *				否则返回-1
		 */
		int isTriangleVertex(const ld::Point3D& pt) const;

		bool isThisTriangle(const ld::Point3D points[3], double precision) const;
		bool isThisTriangle(const ld::Point3D& ptA, const ld::Point3D& ptB, const ld::Point3D& ptC, double precision) const;
	

		/**
		 *		判断点是否在三角形内部
		 *@return	返回点相对于三角形的位置
		 */
		IntersectionType isInTriangle(const ld::Point3D& pt,double precision) const;

		/**
		 *		判断线段是否与三角形相交
		 */
		IntersectionType isIntersectionOfSegment(const ld::LineSegment& segment,double precision) const;

		/**
		 *		判断两个三角面片是否相交
		
		 */
		IntersectionType isIntersection(const Triangle3D& other,double precision) const;

		/**
		 *		判断当前三角形是否在指定的平面上
		 *@pt		平面上的一点
		 *@normal	平面的法线
		 */
		bool isInSamePlane(const ld::Point3D& pt,const ld::Point3D& normal) const;

		bool isInAabbBox(const ld::BvhBox<double, 3>& box) const;

		/**
		 *		获取顶点序号
		 */
		int getPointIndex(const ld::Point3D& pt) const;

		/**
		 *		获取与直线在三角形内部的交点getIntersection
		 */
		bool getIntersectionInTriangle(const ld::Line& line, ld::Point3D& P);

		/**
		 *		获取与直线在三角形内部的交点getIntersection
		 */
		bool getIntersectionInPlane(const ld::Line& line, ld::Point3D& P);

		/**
		 *		计算三角形与平面的交线
		 *@plane		指定的平面
		 *@segment		OUT 输出相交的线段
		 *@return		如果有相交则返回true，否则返回false
		 */
		bool getIntersectionSegment(const Plane3D& plane, double precision, OUT LineSegment& segment) const;

		bool getIntersectionSegment(const ld::Triangle3D& other, double precision, OUT LineSegment& segment) const;

		/**
		 *		获取相交的点
		 */
		IntersectionType getIntersectionPoint(const LineSegment& segment, double precision, OUT ld::Point3D& P) const;

		/**
		 *		获取点到三角形平面的距离
		 */
		double getPointToPlaneDistance(const ld::Point3D& pt) const;

		/**
		 *		获取一个点在三角形平面的投影距离
		 *@pt	待投影的点
		 *@projectionInTriangle	返回当前投影点是否在三角形内部
		 *@return	返回点到平面的距离，同getPointToPlaneDistance的返回值 的绝对值
		 */
		double getProjectionDistance(const ld::Point3D& pt, OUT bool& projectionInTriangle);

		/**
		 *		获取外包围盒
		 */
		void getAabbBox(OUT ld::Point3D& leftTop, OUT ld::Point3D& rightBottom) const;
		static ld::BvhBox<double, 3> getAabbBox(const std::vector<Triangle3D>& triangles);

		ld::BvhBox<double, 3> getAabbBox()const;
		ld::BvhBox<double, 2> getAabbBox2D()const;
		/**
		 *		获取某一轴的跨度
		 *@axis		指定轴需要，0:x轴，1:Y轴，2:Z轴，其他X轴
		 */
		ld::BvhBox<double, 1> getAabbBox1D(int axis) const;
		
		
		/**
		 *		获取最小的点边距
		 */
		int getMinPointLine(double& dist);

		int getMaxAnglePoint(double& angle);

		/**
		 *		获取指定序号的角度
		 */
		double getAngle(int index) const;

		/**
		 *		获取指定边的长度
		 */
		double getEdgeLength(int index) const;

		

		/**
		 *		获取三角形的重心
		 */
		ld::Point3D getCenter() const;

		/**
		 *		计算面积
		 */
		double area() const;

		/**
		 *		计算三个点围成的面积的平方的二倍
		 */
		static double areaSquare2(const ld::Point3D& ptA, const ld::Point3D& ptB, const ld::Point3D& ptC);
	
		/**
		 *		平移
		 */
		Triangle3D& operator -=(const ld::Point3D& offset);
		Triangle3D& operator +=(const ld::Point3D& offset);

		//
		/**
		 *		将整体转换到指定位置
		 */
		static void transform(IN OUT std::vector<Triangle3D>& triangles,const ld::Matrix4x4& pose);

		/**
		 *		通过平面将三角面片分为上下两部分
		 *@plane			切平面
		 *@allTriangles		待切平的三角面片
		 *@aboveTriangles	平面之上的三角面片
		 *@belowTriangles	平面之下的三角面片
		 *@bRecovery		指示aboveTriangles、belowTriangles返回的面片是原面片还是根据切平面旋转后的面片
		 *					true:指示原面片
		 *					false:指示平移旋转后的面片,aboveTriangles的最低Z坐标为0，belowTriangles最高Z坐标为0.
		 *@return			返回拆分之后aboveTriangles + belowTriangles的面片总数
		 */
		static int splitTriangleByPlane(const ld::Plane3D& plane, const std::vector<ld::Triangle3D>& allTriangles
			, OUT std::vector<ld::Triangle3D>& aboveTriangles, OUT std::vector<ld::Triangle3D>& belowTriangles
			, bool bRecovery
		);

		/**
		 *		获取一组面片的重心坐标
		 */
		static ld::Point3D getTrianglesCenter(const std::vector<ld::Triangle3D>& triangles);
	public:
		union
		{
			struct
			{
				ld::Point3D	m_pointA;
				ld::Point3D	m_pointB;
				ld::Point3D	m_pointC;
			};

			ld::Point3D m_points[3];
		};
		
		ld::Point3D		m_normal;
	};

	

	
}

#endif // TRIANGLE_H
