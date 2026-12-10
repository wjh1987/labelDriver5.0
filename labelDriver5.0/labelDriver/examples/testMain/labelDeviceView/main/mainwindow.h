#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <labelDeviceBase.hpp>
#include <labelUiBase.hpp>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(int argc,const char** argv,const char* configFile,QWidget *parent = nullptr);
    ~MainWindow();
     
    void InitDrivers();
signals:

public slots:
    

protected:
    virtual void closeEvent(QCloseEvent* event) override;

    /**
    *      窗口改变尺寸
    */
    virtual void resizeEvent(QResizeEvent* event) override;
private:
    Ui::MainWindow *ui;

    LabelUiBase* m_mainView = nullptr;
    std::string         m_configFile;
    int                 m_argc = 0;
    const char**        m_argv = nullptr;
};
#endif // MAINWINDOW_H
