#include "vision_qmlcad_2d.h"

#include "vision_cad_2d.h"

VisionQmlCad2d::VisionQmlCad2d()
{
    // 设置界面基本参数
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MidButton);
    // 使用高性能渲染
    this->setRenderTarget(QQuickPaintedItem::FramebufferObject);
    // 开启鼠标追踪
    this->setAcceptHoverEvents(true);
}

VisionQmlCad2d::~VisionQmlCad2d()
{
    //qDebug() << "QmlCad被释放" << m_name;

    //    Cad2D* cad = BaseModule::get_module<Cad2D>("");
    //    cad->release_qmlcad(this, m_name);
}

void VisionQmlCad2d::paint(QPainter* painter)
{
    //[1] 尝试获取图片
    if (m_draw->m_paint_mutex.try_lock()) {
        _show_pic = m_draw->m_paint_pic;
        m_draw->m_paint_mutex.unlock();
    }
    //[2] 进行图片的绘制
    painter->drawPixmap(0, 0, _show_pic);
}

void VisionQmlCad2d::init(QString strName)
{
    m_name = strName;
    qDebug() << "QmlCad被创建" << m_name;
    // 通知Cad2D去构建资源
    VisionCad2D* cad = (VisionCad2D*)BaseModule::get_module("VisionCad2D");
    m_pVoidCad = (void*)cad;
    cad->init_qmlcad(this, m_name);
    // 通知Draw更新尺寸

    update_size();
}
void VisionQmlCad2d::remove_cad(QString strName)
{
    VisionCad2D* cad = (VisionCad2D*)BaseModule::get_module("VisionCad2D");
    cad->release_qmlcad(this, strName);
}
void VisionQmlCad2d::update_size()
{
    m_draw->resize(width(), height());
}
void VisionQmlCad2d::set_cad_point(void* pCad) {
    m_pVoidCad = pCad;
}

/************************************ 键鼠标操作 **************************************/
void VisionQmlCad2d::touch_pressed(double x, double y)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->touch_pressed(x, y);
}

void VisionQmlCad2d::touch_release(double x, double y)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->touch_release(x, y);
}

void VisionQmlCad2d::touch_move(double x, double y)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->touch_move(x, y);
}

void VisionQmlCad2d::touch_double_pressed()
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->touch_double_pressed();
}

void VisionQmlCad2d::touch_double_move(double x, double y)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->touch_double_move(x, y);
}

void VisionQmlCad2d::touch_scale(double distance, double x, double y)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->touch_scale(distance, x, y);
}

void VisionQmlCad2d::set_cursor(QString path) {
    if (path == "default") {
        this->unsetCursor();
    }
    else {
        this->setCursor(QCursor(QPixmap(path)));
    }
}

void VisionQmlCad2d::mousePressEvent(QMouseEvent* event)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->mousePressEvent(event);
}

void VisionQmlCad2d::mouseDoubleClickEvent(QMouseEvent* event)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->mouseDoubleClickEvent(event);
}

void VisionQmlCad2d::mouseMoveEvent(QMouseEvent* event)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->mouseMoveEvent(event);
}

void VisionQmlCad2d::mouseReleaseEvent(QMouseEvent* event)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->mouseReleaseEvent(event);
}

void VisionQmlCad2d::wheelEvent(QWheelEvent* event)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->wheelEvent(event);
}

void VisionQmlCad2d::hoverEnterEvent(QHoverEvent* event)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    this->forceActiveFocus();
    cad->hoverEnterEvent(event);
}

void VisionQmlCad2d::hoverMoveEvent(QHoverEvent* event)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->hoverMoveEvent(event);
}

void VisionQmlCad2d::hoverLeaveEvent(QHoverEvent* event)
{
    //鼠标悬浮离开
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->hoverLeaveEvent(event);
}

void VisionQmlCad2d::keyPressEvent(QKeyEvent* event)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->keyPressEvent(event);
}

void VisionQmlCad2d::keyReleaseEvent(QKeyEvent* event)
{
    VisionCad2D* cad = (VisionCad2D*)(m_pVoidCad);
    cad->keyReleaseEvent(event);
}
