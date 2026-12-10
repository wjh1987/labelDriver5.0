/**
 *		key为string的hashtable
 *@author	吴建凰
 *@date		2015年3月29日 
 */
#pragma once
#include "ossHashTable.h"


class OssIntHashNode :public OssHashKey
{
public:
	OssIntHashNode (long *piKey);
	virtual ~OssIntHashNode (void);

	/**
	 *		生成hash值
	 */
	virtual DWord HashVal();

	/**
	 *		比较键值是否一样
	 */
	virtual Bool CompareKey(OssHashKey* obj);

private:
    long *m_piKey;
};
