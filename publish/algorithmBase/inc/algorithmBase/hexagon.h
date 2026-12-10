#ifndef	HEXAGON_H
#define HEXAGON_H

#include "ossLib.h"
#include "point2d.h"
#include "point3d.h"
#include "algorithmBase.h"

namespace ld
{
	//
	class Hexagon
	{
	public:
		Hexagon();
		Hexagon(const Hexagon& hexagon);
		Hexagon(const ld::Point2D& center,double radius);
		Hexagon(const ld::Point3D& center, double radius);

		~Hexagon();

		/**
		 *		获取六个顶点坐标
		 */
		bool getHexagonPoints(OUT std::vector<ld::Point2D>& points);
		bool getHexagonPoints(OUT std::vector<ld::Point3D>& points);

		/**
		 *		获取六个顶点坐标
		 *@points	存放6个顶点坐标(7个元素中，第6个为闭合点与points[0]的数值一致)
		 */
		bool getHexagonPoints(OUT ld::Point2D points[7]);
		bool getHexagonPoints(OUT ld::Point3D points[7]);

		/**
		 *		获取六条边的中心点坐标
		 */
		bool getEdgeCenters(OUT std::vector<ld::Point3D>& edgeCenters);

		/**
		 *		获取六条边的法线
		 */
		bool getEdgeNormals(OUT std::vector<ld::Point3D>& edgeNormals);

		/**
		 *		获取指定边的法线
		 *@edgeIndex		边序号，取值[0,5]
		 */
		static ld::Point2D getHexagonNormal(int edgeIndex);

		const ld::Point2D& center() const;
		void setCenter(const ld::Point2D& center);

		double radius() const;
		void setRadius(double dRadius);

		/**
		 *		指定半径，获取外侧一圈的六边形中心坐标
		 */
		int getAroundCenters(OUT std::vector<ld::Point3D>& aroundCenter) const;
		int getAroundCenters(double radius,OUT std::vector<ld::Point3D>& aroundCenter) const;
		static int getAroundCenters(const ld::Point2D& center,double radius, OUT std::vector<ld::Point2D>& aroundCenter);
		static int getAroundCenters(const ld::Point3D& center, double radius, OUT std::vector<ld::Point3D>& aroundCenter);

		/**
		 *		判断点相对于hexagon的位置
		 */
		IntersectionType getRelativePosition(const ld::Point3D& pt);
	public:
		ld::Point2D		m_center;
		double			m_radius = 0;
	};
}


#endif // LINE_H
