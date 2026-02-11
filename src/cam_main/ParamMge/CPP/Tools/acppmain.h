#ifndef ACPPMAIN_H
#define ACPPMAIN_H

#include "cpp_main.h"

class ACppMain : public CppMain
{
    Q_OBJECT
public:
    ACppMain();
    ~ACppMain();

    // 注册该款软件需要使用的Module
    void create_all_obj() override;

    // Module 通用结构
    void init() override;
    void handle_cmd(QString cmd) override;
    void handle_broadcast(QString cmd, QObject* obj) override;
};

#endif // ACPPMAIN_H
