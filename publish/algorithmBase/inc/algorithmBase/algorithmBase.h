#ifndef	ALGORITHM_BASE_H
#define ALGORITHM_BASE_H
#include "ossLib.h"

namespace ld
{
	typedef enum
	{
		INTERSECTION_NONE,			//没有相交
		INTERSECTION_WITH_POINT,	//与顶点相交
		INTERSECTION_NEARBY,		//相邻，有一条线紧挨着，边要完全重合
		INTERSECTION_WITH_EDGE,		//与边相交，相交或半重合
		INTERSECTION_WITH_INNER,	//内部相交
		INTERSECTION_COUNTLESS,		//无数个交点，一般在重合、平行的情况下
		INTERSECTION_OVERLAP,		//覆盖
		INTERSECTION_TYPE_NUM
	}IntersectionType;
}

#endif // TRIANGLE_H
