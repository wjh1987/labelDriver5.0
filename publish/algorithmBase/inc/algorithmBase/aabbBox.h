#ifndef _AABB_BOX_H
#define _AABB_BOX_H
#include "ossType.h"
#include "ossList.h"
#include "algorithmBase/point3d.h"
#include <functional>

namespace ld
{
	template<typename Scalar, size_t DIM>
	class BvhVec
	{
	public:
		BvhVec();
		BvhVec(const BvhVec& other);

		BvhVec<Scalar, DIM>& operator= (const BvhVec<Scalar, DIM>& other);

		/**
		 *		获取最长轴
		 */
		int maxAxis() const;

		Scalar		m_val[DIM];
	};

	template<typename Scalar, size_t DIM>
	class BvhBox
	{
	public:
		BvhBox();
		BvhBox(const BvhBox<Scalar, DIM>& other);

		/**
		 *		初始化box
		 */
		void initBox(const ld::Point3D& pt);

		void initBox(const BvhBox<Scalar, DIM>& other);

		/**
		 *		判断指定方向上能否再拆分
		 */
		const bool canSplit(Byte dir, Scalar precision) const;

		/**
		 *		判断当前点是否在指定方向的范围内
		 */
		const bool isInRange(Byte dir, Scalar pos) const;

		/**
		 *		判断是否在box内
		 */
		bool isInBox(Scalar* datas, Scalar precision = 0) const;

		Scalar size(Byte dir) const;

		void reset();

		/**
		 *	判断是否相交
		 */
		bool isIntersection(const BvhBox<Scalar, DIM>& other) const ;

		/**
		 *		判断当前box是否在other中
		 *@return		当前box在other中返回true
		 *				否则返回false
		 */
		bool isInBox(const BvhBox<Scalar, DIM>& other) const;

		/**
		 *		判断当前box是否包含other
		 *@return		当前box包含other返回true
		 *				否则返回false
		 */
		bool isContainBox(const BvhBox<Scalar, DIM>& other)const;

		/**
		 *		获取指定维度的宽度
		 */
		Scalar width(int dim) const;

		/**
		 *		获取跨度
		 */
		BvhVec<Scalar,DIM> span() const;

		/**
		 *		获取中心点
		 */
		BvhVec<Scalar, DIM> center() const;

		/**
		 *		获取指定轴的中心点
		 */
		Scalar axisCenter(int iAxis) const;

		/**
		 *		相交的体积
		 *		当前 - other 
		 */
		Scalar intersectionVolume(const BvhBox<Scalar, DIM>& other) const;

		/** 
		 *		获取体积
		 */
		Scalar volume()const;

		/**
		 *		在指定的维度上扩大
		 *			扩大方式为最小值减少width/2,最大值增加width/2
		 */
		void expand(int dim, Scalar width);

		void expand(const ld::Point3D& pt);
		void expand(const ld::BvhBox<Scalar, DIM>& box);
		void expand(const ld::BvhBox<Scalar, DIM>* pBox);

		/**
		 *		平移
		 */
		void translate(Scalar offset[DIM]);

		

		BvhBox<Scalar, DIM>& operator -= (Scalar offset);
		BvhBox<Scalar, DIM>& operator += (Scalar offset);
		BvhBox<Scalar, DIM>& operator= (const BvhBox<Scalar, DIM>& other);

		Scalar minAxis[DIM];
		Scalar maxAxis[DIM];
	};
}

#endif
