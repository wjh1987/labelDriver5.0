/**
 */
#ifndef	RING_H
#define RING_H

#include "ossLib.h"
#include "algorithmBase/point3d.h"
#include "algorithmBase/triangle.h"

namespace ld
{
	class Ring
	{
	public:
		Ring();
		Ring(const Ring& other);
		~Ring();

		int fillTriangles(double precision, OUT std::vector<ld::Triangle3D>& filledTriangles);

		/**
		 *		环形填充三角面片
		 */
		static int fillTriangles(const std::vector<ld::Point3D>& outterPolygonPoints
						, const std::vector<std::vector<ld::Point3D>>& innerPolygonPoints
						,double precision
						,OUT std::vector<ld::Triangle3D>& filledTriangles
		);
	public:
		std::vector<ld::Point3D>				m_outterPolygonPoints;
		std::vector<std::vector<ld::Point3D>>	m_innerPolygonPoints;
	};

	
}

#endif // TRIANGLE_H
