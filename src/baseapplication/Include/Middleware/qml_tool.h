/*****************************************************************************
 * @file     qml_tool.h
 * @author
 * @email
 * @version  V4.0.1
 * @date     2020/12/22
 * @brief    1.属于一个QML的工具类，用与QML和CPP之间通讯
 *           2.对应QML的全局变量是cpp_tool
 *           3.属于BaseModule中的一员，运行在主线程中
 *           4.可以实现QML向各个BaseModule发送指令
 *****************************************************************************/

#ifndef QMLTOOL_H
#define QMLTOOL_H

#include "BaseModule.h"

#include <QTime>
#include <QSettings>
#include <QQuickItem>
#include <QCursor>
#include <QPixmap>
#include <QFileDialog>
#include <QProcess>

class BASEAPPLICATION_EXPORT QmlTool : public BaseModule
{
    Q_OBJECT
public:
    QmlTool(QString name = "QmlTool");

    virtual void handle_cmd(QString cmd) override;

signals:
    void qml_set_para(QString key, QString value);
    void qmlEval(QString cmd);  //QML端执行指令
    void create_qml_obj(QString obj, QVariantList paras);

public:
    //通用功能函数
    Q_INVOKABLE QString get_base_path();
    Q_INVOKABLE QString get_udisk_path();

    //单个格式
    Q_INVOKABLE QStringList get_all_file(QString path, QString filter = "*");
    //多种格式
    Q_INVOKABLE QStringList get_all_files(QString path, QString filter = "*", int nAndDir = 0);
    Q_INVOKABLE QVariantList get_all_dirs(QString path);

    ///202409181746
//    Q_PROPERTY(QStringList listDisk READ tool_GetDiskName)
    Q_INVOKABLE QStringList tool_GetDiskName();
    Q_INVOKABLE QString tool_GetUserPath(QString strPathName);

    // "打开图片", "/home/jana", "Image Files (*.png *.jpg *.bmp)"
    Q_INVOKABLE QString choose_file(QString title, QString path, QString filter);
    Q_INVOKABLE bool    delete_file(QString strPath); //删除对应路径的文件或者文件夹
    Q_INVOKABLE bool    copy_file(QString src, QString tar);//src文件源，tar目标文件名

    Q_INVOKABLE QString choose_dir(QString title, QString path, QString filter); //获取文件夹
    Q_INVOKABLE QString executeLinuxCmd(QString strCmd); //执行shell指令或者shell脚本的方法

public:
    //导出软件工程的功能函数
    Q_INVOKABLE void create_profile(QString filename);
    Q_INVOKABLE void set_proj_para(QString name, QString value);
    Q_INVOKABLE void change_group(QString group);
    Q_INVOKABLE void end_group();
    Q_INVOKABLE void save_file();
    Q_INVOKABLE void set_cursor(QString path)
    {
        emit m_para->set_cursor(path);
    }

    //导入软件工程的功能函数
    Q_INVOKABLE void load_profile(QString filename);
    void create_software(); //创建QMl的软件工程

public:
    QString  m_strYstPath = QString("%1/Project/").arg(STR_MACRO(PRO_PATH));//yzt相关文件存放目录

private:
    QSettings* m_set;    //工程配置文件
};

#endif // QMLTOOL_H
