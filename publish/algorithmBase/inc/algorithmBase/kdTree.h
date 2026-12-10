#ifndef _KD_TREE_H
#define _KD_TREE_H
#include "ossType.h"
#include "ossList.h"

namespace ld
{
	struct KdNode
	{
		KdNode(const double* pos);
		KdNode(const double *pos,int dir);

		const double* pos = nullptr;
		int		dir = 0;
		KdNode* left = nullptr;
		KdNode* right = nullptr;
		KdNode* nextResult = nullptr;
	};

	struct KdhyperRect {
		int dim;
		double* min, * max;              /* minimum/maximum coords */
	};

	class KdTree
	{
	public:
		KdTree(int iDim);
		~KdTree();

		/**
		 *		插入一个节点
		 *@pNode		kd树节点，该节点需要外部创建，并且保证在kdtree存在区间的有效性。
		 */
		bool Insert(KdNode* pNode);
		bool Insert(KdNode& node);

		bool RemoveNode(KdNode* pNode);

		/**
		 *		找最临近的点
		 */
		const KdNode* FindNearest(const double* pos,OUT double& dist) const;

		/**
		 *		找指定区域内的所有点
		 */
		KdNode* FindNearestRange(const double* pos,double radius);

		/**
		 *		找指定区域内的点
		 */
		const KdNode* FindRange(const double* leftTop, const double* rightBottom) const;

		/**
		 *		检查KD树是否OK
		 */
		bool CheckKdTreeIsOk();

		/**
		 *		重置KD树
		 */
		void Reset(int iDim = 2);

		/**
		 *		清除所有节点
		 */
		void Clear();
	private:
		int				m_iDim=2;	//维度
		KdNode*			m_root = nullptr;
		KdhyperRect		m_rect;
	};
}

#define LdKdEntry  OssListEntry




#endif
