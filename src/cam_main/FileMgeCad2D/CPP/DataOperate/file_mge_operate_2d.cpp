#include "file_mge_operate_2d.h"

FileMgeDataOperate::FileMgeDataOperate(QString id, QString module_id)
    : DataOperate(module_id + id)
{
    _id = id;
    qDebug() << "DataOperate Construct" << _id;
}

FileMgeDataOperate::~FileMgeDataOperate()
{
    qDebug() << "DataOperate Release" << _id;
}

void FileMgeDataOperate::handle_cmd(QString cmd)
{
}

void FileMgeDataOperate::init()
{
}