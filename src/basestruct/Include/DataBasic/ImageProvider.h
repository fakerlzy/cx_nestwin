#ifndef IMAGEPROVIDERNEST_H
#define IMAGEPROVIDERNEST_H
#include <QQuickImageProvider>
#include <QDebug>
#include <QImage>

class ImageProviderTemplate : public QQuickImageProvider
{
public:
    ImageProviderTemplate();

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize);

    QImage thumbnali;      //打开yzt文件的缩略图
    QImage m_imgCamera;            //相机的img
    QVector<QImage> m_imgTemplateList; //Image的列表
};

class ImageProviderNest : public QQuickImageProvider
{
public:
    ImageProviderNest();

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize);

    QImage m_imgSource;      //文件底图
    QImage thumbnali;      //放大的缩略图
    QVector<QImage> m_imgPartList; //零件列表
    QVector<QImage> m_imgBoardList; //板材列表
    QVector<QImage> m_imgResultList; //排样结果列表
};

class ImageProviderThumbnali : public QQuickImageProvider
{
public:
    ImageProviderThumbnali();

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize);

    QVector<QImage> m_imgStandardList; //标准图Image的列表
    QVector<QImage> m_imgFavoriteList; //收藏图Image的列表

};

#endif // IMAGEPROVIDERNEST_H
