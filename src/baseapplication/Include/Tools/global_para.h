#ifndef GLOBALPARA_H
#define GLOBALPARA_H

#include <QObject>
#include <QDebug>
#include <QHash>
#include <QThread>
#include <QReadWriteLock>
#include <QMessageBox>
#include <QTime>

#include "BaseParameter.h"

#include <QCloseEvent>
#include <QPushButton>

class AppMessageBox : public QMessageBox {
    Q_OBJECT
public:
    AppMessageBox(QWidget* parent = nullptr) : QMessageBox(parent)
    {
        this->setStandardButtons(AppMessageBox::Ok);
        m_okBtn = this->button(QMessageBox::Ok);
        m_btn = new QPushButton(this);
        m_btn->setText("确 定");
        connect(m_btn, &QPushButton::clicked, this, &AppMessageBox::onOkClicked);
    }
    QPushButton* m_btn = nullptr;
    QAbstractButton* m_okBtn = nullptr;

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        int width = 75;
        int height = 25;
        m_btn->setGeometry(this->width() - width - 11, this->height() - height - 11, width, height);
    }

    void closeEvent(QCloseEvent* event) override {
        this->hide();  // 让窗口隐藏而不是关闭
        event->ignore();  // 忽略关闭事件，防止 Qt 继续处理
    }

    void keyPressEvent(QKeyEvent* event)
    {
        switch (event->key())
        {
        case Qt::Key_Escape:
            this->hide();  // 让窗口隐藏而不是关闭
            break;

        default:
            QDialog::keyPressEvent(event);
        }

        event->ignore();  // 忽略关闭事件，防止 Qt 继续处理
    }

private slots:
    void onOkClicked() {
        this->hide();
    }
};

#define     OriLeftTop      0
#define     OriRightTop     1
#define     OriRightBottom  2
#define     OriLeftBottom   3

class Folderparam;
class BASEAPPLICATION_EXPORT GlobalPara : public BaseParameter
{
    Q_OBJECT
public:
    GlobalPara();
    ~GlobalPara();
    static GlobalPara* get_instance();

    QThread* MAIN_THREAD; //记录主线程
    Folderparam* folder_para = nullptr;//软件总参数
    QMap<QString, Folderparam*> map_fast; //快捷方式存储常用的参数目录
    void set_logfile_path(QString strPath);
private:
    QString m_strLogFilePath;
signals: //全局信号
    void qml_vlog(QString str);  //QML界面打印 Normal Log
    void qml_elog(QString str);  //QML界面打印 Error  Log
    void qml_dlog(QString str);  //QML界面打印 Debug  Log
    void broadcast(QString cmd, QObject* obj = nullptr); //全局广播信号
    void qmlEval(QString cmd);   //C++通知QML直接将字符串当做指令执行

    // QML消息框信号（避免与QML抢焦点）
    void showQmlInfoMesgbox(QString title, QString info);
    void showQmlWarningMesgbox(QString title, QString info);
    void showQmlQuestionMesgbox(QString title, QString info);
    void qmlMsgBoxBtnClicked(int btnIdx);  // QML消息框按钮点击回调

    // CAD控件相关
    void regist_paint2d(QObject* paint2D);
    void set_cursor(QString path); //设置在CAD控件上的鼠标外观

public: //日志消息打印
    Q_INVOKABLE void vlog(QString str, bool bWrite=true);
    Q_INVOKABLE void dlog(QString str, bool bWrite=true);
    Q_INVOKABLE void elog(QString str, bool bWrite=true);
    Q_INVOKABLE void wlog(QString str);
    Q_INVOKABLE QVariant  get_time();
    Q_INVOKABLE QVariant  get_time_z();

public: //模块环境
    QString  get_env();
    void     set_module(QString module_id, QObject* module);
    QObject* get_module(QString module_id);
    QString  get_para_path();
    void     set_para_path(QString strPath);
public: //消息弹窗
    Q_INVOKABLE int  show_mesgbox(QMessageBox& mesgbox);
    Q_INVOKABLE void show_info_mesgbox(QString title, QString info);    //显示通知消息
    Q_INVOKABLE void show_warning_mesgbox(QString title, QString info); //显示警告消息
    Q_INVOKABLE void show_question_mesgbox(QString title, QString info); //显示询问消息
    Q_INVOKABLE void onQmlMsgBoxBtnClicked(int btnIdx);  // QML消息框按钮点击回调
    Q_INVOKABLE int  show_mesgbox(QMessageBox& mesgbox,int nLB_FontSize,int nBtnMinWidth,int nBtnFontSize);
    Q_INVOKABLE void show_info_mesgbox(QString title, QString info,int nLB_FontSize,int nBtnMinWidth,int nBtnFontSize);    //显示通知消息
    Q_INVOKABLE void show_warning_mesgbox(QString title, QString info,int nLB_FontSize,int nBtnMinWidth,int nBtnFontSize); //显示警告消息

private: //私有部分
    //    static GlobalPara* instance;
    QHash<QString, QObject*>  _modules;      //记录所有的BaseModules
    QReadWriteLock            _module_mutex; //BaseModule之间的互斥量
    QString          _folder_para_path;    //软件参数路径
public:
    //QSettings*           m_set=nullptr;        //记录ini的键值对
    AppMessageBox* m_pMesgBox = nullptr;
};

#endif // GLOBALPARA_H
