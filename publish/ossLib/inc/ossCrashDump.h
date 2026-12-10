#ifndef OSS_CRASH_DUMP_H_
#define OSS_CRASH_DUMP_H_

/*
*       等待程序崩溃
* @strDumpFilePath		dump文件存放路径,如果传入NULL则与当前模块目录相同位置存放dump文件。
*   @note:等待程序调用处的崩溃异常
*/
void OssWaitForCrash(const char* strDumpFilePath);

#endif // !OSS_CRASH_DUMP_H_



