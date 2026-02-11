#ifndef ACPPMAIN_H
#define ACPPMAIN_H

#include <BaseApplication/Middleware/BaseCppMain.h>

class ACppMain : public BaseCppMain
{
    Q_OBJECT
public:
    ACppMain();
    ~ACppMain();

    // 注册该款软件需要使用的BaseModule
    void create_all_obj() override;
    void _init_window() override;
    Q_INVOKABLE void reloadSoft();//退出软件

    // BaseModule 通用结构
    void init() override;
    void handle_cmd(QString cmd) override;
    void handle_broadcast(QString cmd, QObject* obj);
};

#endif // ACPPMAIN_H
