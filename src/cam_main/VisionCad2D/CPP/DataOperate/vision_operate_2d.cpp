#include "vision_operate_2d.h"

VisionDataOperate::VisionDataOperate(QString id, QString module_id)
    : DataOperate(module_id + id)
{
    _id = id;
    qDebug() << "DataOperate Construct 111" << _id;
}

VisionDataOperate::~VisionDataOperate()
{
    qDebug() << "DataOperate Release" << _id;
}

void VisionDataOperate::handle_cmd(QString cmd)
{
}

void VisionDataOperate::init()
{
}
