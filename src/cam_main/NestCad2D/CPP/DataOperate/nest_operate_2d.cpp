#include "nest_operate_2d.h"

NestDataOperate::NestDataOperate(QString id, QString module_id)
    : DataOperate(module_id + id)
{
    _id = id;
    qDebug() << "DataOperate Construct 111" << _id;
}

NestDataOperate::~NestDataOperate()
{
    qDebug() << "DataOperate Release" << _id;
}

void NestDataOperate::handle_cmd(QString cmd)
{
}

void NestDataOperate::init()
{
}