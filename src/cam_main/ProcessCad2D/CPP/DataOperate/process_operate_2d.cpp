#include "process_operate_2d.h"

ProcessDataOperate::ProcessDataOperate(QString id, QString module_id)
    : DataOperate(module_id + id)
{
    _id = id;
    qDebug() << "DataOperate Construct" << _id;
}

ProcessDataOperate::~ProcessDataOperate()
{
    qDebug() << "DataOperate Release" << _id;
}

void ProcessDataOperate::handle_cmd(QString cmd)
{
}

void ProcessDataOperate::init()
{
}