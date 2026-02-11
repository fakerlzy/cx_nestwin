#include "nest_qmlcad_2d.h"

#include "nest_cad_2d.h"

NestQmlCad2d::NestQmlCad2d()
{
    // 设置界面基本参数
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MidButton);
    // 使用高性能渲染
    this->setRenderTarget(QQuickPaintedItem::FramebufferObject);
    // 开启鼠标追踪
    this->setAcceptHoverEvents(true);
}

NestQmlCad2d::~NestQmlCad2d()
{
    //qDebug() << "QmlCad被释放" << m_name;

    //    Cad2D* cad = BaseModule::get_module<Cad2D>("");
    //    cad->release_qmlcad(this, m_name);
}

void NestQmlCad2d::paint(QPainter* painter)
{
    //[1] 尝试获取图片
    if (m_draw->m_paint_mutex.try_lock()) {
        _show_pic = m_draw->m_paint_pic;
        m_draw->m_paint_mutex.unlock();
    }
    //[2] 进行图片的绘制
    painter->drawPixmap(0, 0, _show_pic);
}

void NestQmlCad2d::init(QString strName)
{
    m_name = strName;
    qDebug() << "QmlCad被创建" << m_name;
    // 通知Cad2D去构建资源
    NestCad2D* cad = (NestCad2D*)BaseModule::get_module("NestCad2D");
    m_pVoidCad = (void*)cad;
    cad->init_qmlcad(this, m_name);
    // 通知Draw更新尺寸

    update_size();
}
void NestQmlCad2d::remove_cad(QString strName)
{
    NestCad2D* cad = (NestCad2D*)BaseModule::get_module("NestCad2D");
    cad->release_qmlcad(this, strName);
}
void NestQmlCad2d::update_size()
{
    m_draw->resize(width(), height());
}
void NestQmlCad2d::set_cad_point(void* pCad) {
    m_pVoidCad = pCad;
}

/************************************ 键鼠标操作 **************************************/
void NestQmlCad2d::touch_pressed(double x, double y)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->touch_pressed(x, y);
}

void NestQmlCad2d::touch_release(double x, double y)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->touch_release(x, y);
}

void NestQmlCad2d::touch_move(double x, double y)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->touch_move(x, y);
}

void NestQmlCad2d::touch_double_pressed()
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->touch_double_pressed();
}

void NestQmlCad2d::touch_double_move(double x, double y)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->touch_double_move(x, y);
}

void NestQmlCad2d::touch_scale(double distance, double x, double y)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->touch_scale(distance, x, y);
}

void NestQmlCad2d::set_cursor(QString path) {
    if (path == "default") {
        this->unsetCursor();
    }
    else {
        this->setCursor(QCursor(QPixmap(path)));
    }
}

void NestQmlCad2d::mousePressEvent(QMouseEvent* event)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->mousePressEvent(event);
}

void NestQmlCad2d::mouseDoubleClickEvent(QMouseEvent* event)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->mouseDoubleClickEvent(event);
}

void NestQmlCad2d::mouseMoveEvent(QMouseEvent* event)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->mouseMoveEvent(event);
}

void NestQmlCad2d::mouseReleaseEvent(QMouseEvent* event)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->mouseReleaseEvent(event);
}

void NestQmlCad2d::wheelEvent(QWheelEvent* event)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->wheelEvent(event);
}

void NestQmlCad2d::hoverEnterEvent(QHoverEvent* event)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    this->forceActiveFocus();
    cad->hoverEnterEvent(event);
}

void NestQmlCad2d::hoverMoveEvent(QHoverEvent* event)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->hoverMoveEvent(event);
}

void NestQmlCad2d::hoverLeaveEvent(QHoverEvent* event)
{
    //鼠标悬浮离开
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->hoverLeaveEvent(event);
}

void NestQmlCad2d::keyPressEvent(QKeyEvent* event)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->keyPressEvent(event);
}

void NestQmlCad2d::keyReleaseEvent(QKeyEvent* event)
{
    NestCad2D* cad = (NestCad2D*)(m_pVoidCad);
    cad->keyReleaseEvent(event);
}
