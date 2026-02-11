#ifndef FILEMGEIMAGEPROVIDER2D_H
#define FILEMGEIMAGEPROVIDER2D_H

#include <QObject>
#include <QDebug>
#include <QMutex>
#include <QImage>
#include <QQuickImageProvider>
#include <QHash>
#include <QFontDatabase>
class FileMgeImageProvider2d : public QQuickImageProvider
{
public:
    FileMgeImageProvider2d() : QQuickImageProvider(QQuickImageProvider::Image)
    {
        qDebug() << "ImageProvider construct";
    }

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) {
        if (id.startsWith("bit")) { //返回相机图像
            return img;
        }
        else if (id.startsWith("thumbnail")) {
            return thumbnali;
        }
        else { //返回缩略图
            QStringList slist = id.split("#");
            int index = slist.at(0).toInt();
            if (index < m_list_thumbnali.count()) {
                return m_list_thumbnali.at(index);
            }
        }
        // 找不到图像，返回一个空的
        return QImage(60, 60, QImage::Format_Mono);
    }

    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) {
        return QPixmap::fromImage(img);
    }

    QImage thumbnali;      //打开yzt文件的缩略图
    QImage img;            //相机的img
    QList<QImage> m_list_thumbnali; //Image的列表
};

#endif // PROCESSIMAGEPROVIDER2D_H
