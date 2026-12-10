/**
 *      参数解析
 */
#ifndef OSS_ARGS_H_
#define OSS_ARGS_H_
#include <json/ossJson.h>

/**
 *		解析main函数的入口参数
 */
bool parseMainArgs(OssJson& args, int argc, char* argv[]);

#endif
