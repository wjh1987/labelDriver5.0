#ifndef _OSS_MEMORY_POOL_H_
#define _OSS_MEMORY_POOL_H_
#include "ossType.h"
#include <vector>

template <typename T>
class OssMemoryPool
{
public:
	OssMemoryPool()
	{
		//
	}
	OssMemoryPool(int capacity)
	{
		std::vector<T>* nodes = new std::vector<T>();
		nodes->resize(capacity);
		m_nodeGroups.push_back(nodes);
		m_lastGroup = 0;
		m_lastGroupCursor = 0;
	}

	~OssMemoryPool()
	{
		//
	}

	/**
	 *		获取一个空闲点
	 */
	T& getLastFreeNode()
	{
		//优先使用释放列表中的
		if (m_freeNodes.size() > 0)
		{
			return *(m_freeNodes[m_freeNodes.size() - 1]);
		}

		if (m_nodeGroups.size() == 0)
		{
			std::vector<T>* nodes = new std::vector<T>();
			nodes->resize(1000);
			m_nodeGroups.push_back(nodes);
			m_lastGroup = 0;
			m_lastGroupCursor = 0;
		}

		std::vector<T>* nodes = m_nodeGroups[m_lastGroup];
		if (m_lastGroupCursor >= nodes->size())
		{
			if (m_lastGroup >= m_nodeGroups.size() - 1)
			{
				std::vector<T>* newNodes = new std::vector<T>();
				newNodes->resize(nodes->size() * 2);
				m_nodeGroups.push_back(newNodes);

				nodes = newNodes;
			}
			else
			{
				nodes = m_nodeGroups[m_lastGroup + 1];
			}

			m_lastGroup++;
			m_lastGroupCursor = 0;
		}

		T& node = nodes->at(m_lastGroupCursor);
		
		return node;
	}

	/**
	 *		使用最后一个空闲点
	 */
	T& useLastFreeNode()
	{
		if (m_freeNodes.size() > 0)
		{
			T& node = *m_freeNodes[m_freeNodes.size() - 1];

			m_freeNodes.erase(m_freeNodes.end() - 1);
			return node;
		}

		T& node = getLastFreeNode();
		m_lastGroupCursor++;
		m_allNodes.push_back(&node);

		return node;
	}

	/**
	 *		释放一个节点
	 */
	void freeNode(T& node)
	{
		m_freeNodes.push_back(&node);
	}

	std::vector<T*>& getAllNodes()
	{
		return m_allNodes;
	}
	const std::vector<T*>& getAllNodes() const
	{
		return m_allNodes;
	}

	void reset()
	{
		m_lastGroup = 0;
		m_lastGroupCursor = 0;
		m_allNodes.clear();
		m_freeNodes.clear();
	}

	int getNodeCount() const
	{
		return m_allNodes.size();
	}

	T& push_back(T& ele)
	{
		T& var = useLastFreeNode();
		var = ele;

		return var;
	}

	int size()const
	{
		return m_allNodes.size();
	}

	T* operator[](int index)
	{
		if (index < 0 || index >= m_allNodes.size())
		{
			return nullptr;
		}

		return m_allNodes[index];
	}
private:
	std::vector<std::vector<T>*>	m_nodeGroups;
	int m_lastGroup = 0;
	int m_lastGroupCursor = 0;
	std::vector<T*>			m_allNodes;
	std::vector<T*>			m_freeNodes;
};
#endif