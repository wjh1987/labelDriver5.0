// dllmain.cpp : 定义 DLL 应用程序的入口点。
#include "logUdp.h"


//声明驱动版本和入口入口
OSS_EXTERN_BEG
	OssVersion g_version={
		"V5.0.0.0",
		"logUdp",
		"wjh",
		__DATE__ " " __TIME__,
		"create log udp driver wmissing 2023.12.19\n"   //不能加逗号，多次信息一次增加
		"\n\n"
};

LABEL_DRIVER_ENTRY(LogUdp)
OSS_EXTERN_END
