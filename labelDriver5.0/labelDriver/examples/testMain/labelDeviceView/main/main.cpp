#include "mainwindow.h"
#include <QApplication>
#include <crtdbg.h>
#include "ossDir.h"


int labelviewMain(int argc, const char **argv)
{
    char acWorkingDir[OSS_MAX_PATH] = {0};
    OssGetModuleDir(acWorkingDir,sizeof(acWorkingDir));
    OssSetWorkingDirectory(acWorkingDir);

    printf("acWorkingDir:%s\n", acWorkingDir);

    //
    const char* configFile = "./config/labelDriver.cfg";
    if (argc > 1)
    {
        if (strstr(argv[1],".cfg") != nullptr)
        {
            configFile = argv[1];
        }
    }

    QApplication a(argc, (char**)argv);
    MainWindow w(argc, argv,configFile);
    w.show();
    a.exec();

    return 0;
}

int main(int argc, const char* argv[])
{
    labelviewMain(argc, argv);
    _CrtDumpMemoryLeaks();

    return 0;
}
