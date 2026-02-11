#include "Include/DataBasic/ImageProvider.h"

ImageProviderTemplate::ImageProviderTemplate() : QQuickImageProvider(QQuickImageProvider::Image)
{
    qDebug() << "ImageProvider construct";
}
QImage ImageProviderTemplate::requestImage(const QString& id, QSize* size, const QSize& requestedSize) {
    if (id.startsWith("camera")) { //返回相机图像
        (*size) = requestedSize;
        return m_imgCamera;
    }
    else if (id.startsWith("thumbnail")) {
        (*size) = requestedSize;
        return thumbnali;
    }
    else if (id.startsWith("template_lib")) { //返回缩略图
        QStringList slist = id.split("##");
        int index = slist.at(1).toInt();
        if (index < m_imgTemplateList.count()) {
            return m_imgTemplateList.at(index);
        }
    }
    (*size) = QSize(60, 60);

    // 找不到图像，返回一个空的
    return QImage(60, 60, QImage::Format_Mono);
}

ImageProviderNest::ImageProviderNest() : QQuickImageProvider(QQuickImageProvider::Image)
{
    qDebug() << "ImageProvider construct";
}
QImage ImageProviderNest::requestImage(const QString& id, QSize* size, const QSize& requestedSize) {
    (*size) = requestedSize;
    if (id.startsWith("source")) { //返回相机图像
        return m_imgSource;
    }
    else if (id.startsWith("thumbnail")) {
        (*size) = requestedSize;
        return thumbnali;
    }
    else if (id.startsWith("part_lib")) {
        QStringList slist = id.split("##");
        int index = slist.at(1).toInt();
        if (index < m_imgPartList.count()) {
            return m_imgPartList.at(index);
        }
    }
    else if (id.startsWith("board_lib")) {
        QStringList slist = id.split("##");
        int index = slist.at(1).toInt();
        if (index < m_imgBoardList.count()) {
            return m_imgBoardList.at(index);
        }
    }
    else if (id.startsWith("result_lib")) {
        QStringList slist = id.split("##");
        int index = slist.at(1).toInt();
        if (index < m_imgResultList.count()) {
            return m_imgResultList.at(index);
        }
    }
    else {
        (*size) = QSize(60, 60);
    }

    // 找不到图像，返回一个空的
    return QImage(60, 60, QImage::Format_Mono);
}
ImageProviderThumbnali::ImageProviderThumbnali() : QQuickImageProvider(QQuickImageProvider::Image)
{

}

QImage ImageProviderThumbnali::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    (*size) = requestedSize;
    if (id.startsWith("Standard_lib")) { //
        QStringList slist = id.split("##");
        int index = slist.at(1).toInt();
        if (index < m_imgStandardList.count()) {
            return m_imgStandardList.at(index);
        }
    }
    else if (id.startsWith("Favorite_lib")) { //
        QStringList slist = id.split("##");
        int index = slist.at(1).toInt();
        if (index < m_imgStandardList.count()) {
            return m_imgStandardList.at(index);
        }
    }
    (*size) = QSize(60, 60);

    // 找不到图像，返回一个空的
    return QImage(60, 60, QImage::Format_Mono);
}
