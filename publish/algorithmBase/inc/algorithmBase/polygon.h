#ifndef	POLYGON_H
#define POLYGON_H
#include "ossLib.h"
#include "algorithmBase/point3d.h"
#include "algorithmBase/line.h"
#include "algorithmBase/lineSegment.h"
#include "algorithmBase/plane.h"
#include "algorithmBase/triangle.h"
#include "hash/ossHashTable.h"

namespace ld
{
	class Polygon
	{
	public:
		Polygon();
		Polygon(const std::vector<ld::Point3D>&points);
		Polygon(const Polygon& other);
		~Polygon();

		/**
		 *		通过线段设置多边形顶点
		 *@lineSegments		待设置的线段
		 *@remainder		剩余没有使用的线段
		 */
		bool setPoints(const std::vector<ld::LineSegment>& lineSegments, OUT std::vector<ld::LineSegment>&remainder);

		/**
		 *		将顶点按逆时针顺序排列anticlockwise
		 */
		bool anticlockwiseSort();
		static bool anticlockwiseSort(std::vector<ld::Point3D>& points);

		/**
		 *		填充三角面片
		 *@return 成功返回填充面片的个数
		 *			失败返回0
		 */
		int fillTriangles(OUT std::vector<ld::Triangle3D>& filledTriangles, double precision);

		/**
		 *		将多边形用三角面片填充
		 */
		static int fillTriangles(const std::vector<ld::Point3D>&points, double precision,OUT std::vector<ld::Triangle3D>& filledTriangles);

		static int fillTriangles(const std::vector<ld::LineSegment>& segments, OUT std::vector<ld::Triangle3D>& filledTriangles);

		static int fillTriangles(const std::vector<ld::LineSegment>& boundarySegments, const std::vector<ld::LineSegment>& innerSegments, OUT std::vector<ld::Triangle3D>& filledTriangles);


		/**
		 *		计数多边形的有向面积
		 */
		static double calculateSignedAreaXY(const std::vector<ld::Point3D>& points);

		/**
		 *		将线段分组
		 *@lineSegments		待分组的线段
		 *@groupedSegments	分好组的线段
		 */
		static int groupLineSegments(const std::vector<ld::LineSegment>& lineSegments, OUT std::vector<std::vector<ld::LineSegment>>& groupedSegments);

		/**
		 *		将线段分为闭合组和线条组Divide line segments into closed groups and line groups
		 */
		static int drivedIntoPolygonAndBrokenLines(const std::vector<ld::LineSegment>& segments
												, OUT std::vector<std::vector<ld::Point3D>>& polygonLines
												, OUT std::vector<std::vector<ld::Point3D>>& brokenLines);

		static int polygonToSegments(std::vector<std::vector<ld::Point3D>>& polygonPoints
			, std::vector<ld::LineSegment>& segments);

		static int polygonToSegments(std::vector<ld::Point3D>& polygonPoints
			, std::vector<ld::LineSegment>& segments);

		static int brokenToSegments(std::vector<std::vector<ld::Point3D>>& brokenPoints
			, std::vector<ld::LineSegment>& segments);

		static int brokenToSegments(std::vector<ld::Point3D>& brokenPoints
			, std::vector<ld::LineSegment>& segments);

		/**
		 *		判断一个点是否在多边形内部
		 *@polygonPoints		多边形点，要求这些点在一个平面上，约定传入时z值都为0
		 *@pt					待测试点，要求pt.z = 0，只根据xy轴进行判断是否在多边形内。
		 *@return				在多边形内返回true，否在返回false
		 */
		static bool isInPolygon(const std::vector<ld::Point3D>& polygonPoints, const ld::Point3D& pt);
	public:
		std::vector<ld::Point3D>	m_points;
	};

	
}

#endif // TRIANGLE_H
