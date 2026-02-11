#include "Include/Middleware/QmlSignal.h"
#include<QImage>
#include "./Global.h"
// 进行static变量初始化
//QmlSignal* QmlSignal::m_instance = new QmlSignal;

QmlSignal::QmlSignal()
{
    qDebug() << "ATransmit construct";
}

QmlSignal::~QmlSignal()
{
    qDebug() << "ATransmit release";
}

QmlSignal* QmlSignal::get_instance()
{
    return m_instance_qmlsignal;
}

void QmlSignal::set_image(QImage image)
{
    *m_image = image;
}