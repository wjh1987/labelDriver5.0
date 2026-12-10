#ifndef _BVH_TREE_H
#define _BVH_TREE_H
#include "ossType.h"
#include "ossList.h"
#include "algorithmBase/point3d.h"
#include "algorithmBase/aabbBox.h"
#include <functional>

namespace ld
{
	template<typename Scalar, size_t DIM>
	class BvhNode
	{
	public:
		BvhNode();

		ld::BvhBox<Scalar, DIM> m_box;
	};

	template<typename Scalar,size_t DIM>
	class BvhTree
	{
	public:
		BvhTree();
		~BvhTree();

		bool buildTree(std::vector<BvhNode<Scalar, DIM>*>& nodes);

		/**
		 *		插入一个节点
		 */
		bool Insert(BvhNode<Scalar, DIM>& node);

		/**
		 *		移除指定的节点
		 */
		bool RemoveNode(BvhNode<Scalar, DIM>* pNode);
		bool RemoveNode(BvhNode<Scalar, DIM>& pNode);

		/**
		 *		找最临近的点
		 */
		int FindElement(const BvhBox<Scalar,DIM>& aabbBox, std::vector<const ld::BvhNode<Scalar, DIM>*>& nodes);

		/**
		 *		找指定的节点
		 */
		int FindBvhNode(const BvhNode<Scalar, DIM>* node,std::vector<std::pair<int, BvhBox<Scalar, DIM>>>& positions);

		/**
		 *		重置
		 */
		void Reset();

		bool IsEmpty() const;

		/**
		 *		打印内部树状结构
		 */
		void PrintTreeStructure();

		/**
		 *		检查BVH树是否OK
		 */
		bool checkBvhTree();

	private:
		void*		m_root = nullptr;
	};
}

#define LdBvhEntry  OssListEntry




#endif
