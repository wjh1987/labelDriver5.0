#include "labelDeviceBase.hpp"
#include <crtdbg.h>
#include <conio.h>
//#include <vld.h>
#include <ossDir.h>


//#pragma comment( linker, "/subsystem:\"windows\" /entry:\"mainCRTStartup\"" )

int consoleMain(int argc, char** argv)
{
	OssVersion* version = DriverGetVersion();
	if (version)
	{
		printf( "     name:%s\n"
				"  version:%s\n"
				"   author:%s\n"
				"     date:%s\n"
				"     desc:%s\n"
			,version->name,version->version,version->author,version->date,version->desc);
	}

	const char* configFile = "./config/labelDriver.cfg";
	if (argc > 1)
	{
		configFile = argv[1];
	}

	LabelDeviceBase* deviceMain = CreateDriverInstance(nullptr);
	if (deviceMain == nullptr)
	{
		printf("create driver instance failed\n");
		return 0;
	}

	OssJson initParam;
	/**
	*@initJson       初始化参数
		* 需要包含如下内容，不保护则会默认
		* initJson["id"] = "deviceMain"       //默认的设备ID
		* 以下参数在首次调用接口时需要
		* initJson["drvDir"] = "./drvs"       //驱动的存放路径
		* initJson["labelConfig"] = "./labelConfig.cfg" //实例化驱动的配置文件
		* initJson["needConsoleLog"] = true //是否需要注册控制台输出的日志
	 */
	initParam["labelConfig"] = configFile;
	if (!deviceMain->DeviceInit(initParam))
	{
		printf("device init failed\n");
		FreeDriverInstance(deviceMain);
	}

	if (!deviceMain->DeviceStart())
	{
		printf("device start failed\n");
		deviceMain->DeviceDeinit();
		FreeDriverInstance(deviceMain);
		return false;
	}

	deviceMain->Running();
	
	deviceMain->DeviceStop();
	deviceMain->DeviceDeinit();
	FreeDriverInstance(deviceMain);

	return 0;
}

int main(int argc, char** argv)
{
	for (size_t i = 0; i < argc; i++)
	{
		printf("argv[%d]:%s\n", i, argv[i]);
	}

	char acWorkingDir[OSS_MAX_PATH] = { 0 };
	OssGetModuleDir(acWorkingDir, sizeof(acWorkingDir));
	OssSetWorkingDirectory(acWorkingDir);

	printf("acWorkingDir:%s\n", acWorkingDir);

	consoleMain(argc, argv);

	//内存泄露检测会检测调用该函数前还未是否的堆变量，故将此函数与其他函数分开调用，防止误检测。
	//_CrtDumpMemoryLeaks();
	return 0;
}