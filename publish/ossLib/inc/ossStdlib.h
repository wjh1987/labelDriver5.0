/**
 *      标准接口
 */
#ifndef OSS_STDLIB_H_
#define OSS_STDLIB_H_
#include <ossType.h>
#include <stdlib.h>

OSS_EXTERN_BEG
/**
 *      获取随机数
 */
int OssRand();

/**
 *      将内存清空
 */
void OssBeZero(Byte *pbAddr, int iLen);

/**
 *      内存拷贝
 *@return   返回指向dest的指针
 */
void *OssMemcpy(void *dest, const void *src, int n);

/**
 *      内存设置
 *@return   返回指向s的指针
 */
void *OssMemset(void *s, int c, int n);

/**
 *		断言
 *@bCondition       为true时不会触发
 *                  为false会触发断言
 */
void OssAssert(bool bCondition);


OSS_EXTERN_END

#endif
