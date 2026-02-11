#include "file_mge_cad_2d.h"

#include <qlogging.h>
#include <qnamespace.h>
#include <qstring.h>
#include "file_mge_qmlcad_2d.h"

#include <qquickpainteditem.h>
#include "BaseModule.h"

FileMgeQmlCad2d::FileMgeQmlCad2d()
{
    // 设置界面基本参数
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
    // 使用高性能渲染
    this->setRenderTarget(QQuickPaintedItem::FramebufferObject);
    // 开启鼠标追踪
    this->setAcceptHoverEvents(true);
}

FileMgeQmlCad2d::~FileMgeQmlCad2d()
{
    qDebug() << "QmlCad被释放" << m_name;
    //    Cad2D* cad = BaseModule::get_module<Cad2D>("");
    //    cad->release_qmlcad(this, m_name);
}

void FileMgeQmlCad2d::paint(QPainter* painter)
{
    //[1] 尝试获取图片
    /*QMutexLocker locker(&m_draw->m_paint_mutex);//lxz 这个锁加了不显示预览画布
    if (m_draw->m_paint_mutex.try_lock()) {*/
        //_show_pic = m_draw->m_paint_pic;
  /*      m_draw->m_paint_mutex.unlock();
    }*/
    //[2] 进行图片的绘制
    painter->drawPixmap(0, 0, m_draw->m_paint_pic);
}

void FileMgeQmlCad2d::init(QString strName)
{
    m_name = strName;
    qDebug() << "QmlCad被创建" << m_name;
    // 通知Cad2D去构建资源
    FileMgeCad2D* cad = (FileMgeCad2D*)BaseModule::get_module("FileMgeCad2D");
    m_pVoidCad = (void*)cad;
    cad->init_qmlcad(this, m_name);
    // 通知Draw更新尺寸

    update_size();
}
void FileMgeQmlCad2d::remove_cad(QString strName)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)BaseModule::get_module("FileMgeCad2D");
    cad->release_qmlcad(this, strName);
}

void FileMgeQmlCad2d::update_size()
{
    if(m_draw)
        m_draw->resize(width(), height());
}
void FileMgeQmlCad2d::set_cad_point(void* pCad) {
    m_pVoidCad = pCad;
}

/************************************ 键鼠标操作 **************************************/
void FileMgeQmlCad2d::touch_pressed(double x, double y)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->touch_pressed(x, y);
}

void FileMgeQmlCad2d::touch_release(double x, double y)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->touch_release(x, y);
}

void FileMgeQmlCad2d::touch_move(double x, double y)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->touch_move(x, y);
}

void FileMgeQmlCad2d::touch_double_pressed()
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->touch_double_pressed();
}

void FileMgeQmlCad2d::touch_double_move(double x, double y)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->touch_double_move(x, y);
}

void FileMgeQmlCad2d::touch_scale(double distance, double x, double y)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->touch_scale(distance, x, y);
}

void FileMgeQmlCad2d::set_cursor(QString path) {
    if (path == "default") {
        this->unsetCursor();
    }
    else {
        this->setCursor(QCursor(QPixmap(path)));
    }
}

void FileMgeQmlCad2d::mousePressEvent(QMouseEvent* event)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->mousePressEvent(event);
}

void FileMgeQmlCad2d::mouseDoubleClickEvent(QMouseEvent* event)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->mouseDoubleClickEvent(event);
}

void FileMgeQmlCad2d::mouseMoveEvent(QMouseEvent* event)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->mouseMoveEvent(event);
}

void FileMgeQmlCad2d::mouseReleaseEvent(QMouseEvent* event)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->mouseReleaseEvent(event);
}

void FileMgeQmlCad2d::wheelEvent(QWheelEvent* event)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->wheelEvent(event);
}

void FileMgeQmlCad2d::hoverEnterEvent(QHoverEvent* event)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    this->forceActiveFocus();
    cad->hoverEnterEvent(event);
}

void FileMgeQmlCad2d::hoverMoveEvent(QHoverEvent* event)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->hoverMoveEvent(event);
}

void FileMgeQmlCad2d::hoverLeaveEvent(QHoverEvent* event)
{
    //鼠标悬浮离开
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->hoverLeaveEvent(event);
}

void FileMgeQmlCad2d::keyPressEvent(QKeyEvent* event)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->keyPressEvent(event);
}

void FileMgeQmlCad2d::keyReleaseEvent(QKeyEvent* event)
{
    FileMgeCad2D* cad = (FileMgeCad2D*)(m_pVoidCad);
    cad->keyReleaseEvent(event);
}
