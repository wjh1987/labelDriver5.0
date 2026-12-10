#ifndef CONVEX_HULL_H
#define CONVEX_HULL_H

#include <vector>
#include "point2d.h"

namespace ld {
	class ConvexHull 
	{
	public:
		/**
		*		计算点集的凸包
		*@points	输入的二维点集
		*@return	返回该点集的凸包点的数量
		* 凸包的点集保存到成员变量m_hullPoint中，通过getHullPoint函数获取。
		* 输出的凸包点按照逆时针顺序排列
		*/
		int convexHullCom(const std::vector<ld::Point2D>& points);

		/**
		*      获取凸包上的点
		*      @ index 凸包点集向量中任一点的下标(不是凸包上的极点在整个点集中的序号)
		*      @ return 凸包点集对应的向量中下标为index的极点。
		*/
		std::vector<ld::Point2D>& getVertex()
		{
			return m_onHull;
		}

		/**
		*      获取凸包上的点在点集中的索引向量
		*      @ index 凸包点集对应的序号向量中任一序号的下标
		*      @ return 凸包点集对应的序号向量中下标为index的极点序号。
		*/
		std::vector<int>& getVertexIndex()
		{
			return m_onHullIndex;
		}

		/**
		*		角度法判断点是否在凸包内
		*@point	待判断的点
		*@return	该点在凸包内返回True，不在返回False。
		*/
		bool isInConvexHullWithAngle(const ld::Point2D& point) const ;

		/**
		*		向量叉积法判断点是否在凸包内
		*@point	待判断的点
		*@return	该点在凸包内返回True，不在返回False。
		*/
		bool isInConvexHullWithCross(const ld::Point2D& point) const;
	private:
		// 在多通道存储数据的方法中，多个通道得同步操作。
		std::vector<int> m_onHullIndex;   // 凸包上的点在点集中的索引。
		std::vector<ld::Point2D> m_onHull;  // 凸包上的点。
	};
}


#endif
