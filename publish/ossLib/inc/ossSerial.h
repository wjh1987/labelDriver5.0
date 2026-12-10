/**
 *		串口通信模块
 *@date		2025年8月14日
 */
#ifndef OSS_SERIAL_H_
#define OSS_SERIAL_H_
#include <ossType.h>

OSS_EXTERN_BEG

/**
 *		打开串口
 *@serialName		串口名称
 *@baudRate			波特率
 *@notes			Windows系统中，​COM1-COM9可直接用名称访问，
 *					但COM10及以上需使用\\.\前缀（如\\.\COM89）。
 *					若未加前缀，系统会将COM89视为普通文件而非串口设备，导致打开失败。
 */
Handle OssOpenSerial(const char* serialName, int baudRate);

/**
 *		关闭串口
 */
void OssCloseSerial(Handle hSerial);

/** 
 *		读取串口数据
 *@hSerial		串口句柄，OssOpenSerial返回值
 *@buffer		存放数据的缓存
 *@iBufferMax	缓存的最大大小
 *@return		成功返回实际读取到的数据大小
 *				失败返回小于0的数值
 */
int OssReadSerialData(Handle hSerial, Byte* buffer, int iBufferMax);

/**
 *		写串口数据
 *@hSerial		串口句柄，OssOpenSerial返回值
 *@data			需要发送的数据
 *@iDataLen		发送数据的大小
 *@return		成功返回实际发送的数据大小
 *				失败返回小于0的数值
 */
int OssWriteSerialData(Handle hSerial, const Byte* data, int iDataLen);

/**
 *		设置串口的读取总超时时间
 */
bool OssSetSerialReadTimeout(Handle hSerial, DWord dwTimeout);

OSS_EXTERN_END
#endif
