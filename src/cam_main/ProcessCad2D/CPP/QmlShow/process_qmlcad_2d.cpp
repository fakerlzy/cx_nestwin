#include "process_qmlcad_2d.h"

#include "process_cad_2d.h"

ProcessQmlCad2d::ProcessQmlCad2d()
{
    // 设置界面基本参数
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MidButton);
    // 使用高性能渲染
    this->setRenderTarget(QQuickPaintedItem::FramebufferObject);
    // 开启鼠标追踪
    this->setAcceptHoverEvents(true);
}

ProcessQmlCad2d::~ProcessQmlCad2d()
{
    //qDebug() << "QmlCad被释放" << m_name;

    //    Cad2D* cad = BaseModule::get_module<Cad2D>("");
    //    cad->release_qmlcad(this, m_name);
}

void ProcessQmlCad2d::paint(QPainter* painter)
{
    //[1] 尝试获取图片
    if (m_draw->m_paint_mutex.try_lock()) {
        _show_pic = m_draw->m_paint_pic;
        m_draw->m_paint_mutex.unlock();
    }
    //[2] 进行图片的绘制
    painter->drawPixmap(0, 0, _show_pic);
}

void ProcessQmlCad2d::init(QString strName)
{
    m_name = strName;
    qDebug() << "QmlCad被创建" << m_name;
    // 通知Cad2D去构建资源
    ProcessCad2D* cad = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    m_pVoidCad = (void*)cad;
    cad->init_qmlcad(this, m_name);
    // 通知Draw更新尺寸

    update_size();
}
void ProcessQmlCad2d::remove_cad(QString strName)
{
    ProcessCad2D* cad = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    cad->release_qmlcad(this, strName);
}
void ProcessQmlCad2d::update_size()
{
    m_draw->resize(width(), height());
}
void ProcessQmlCad2d::set_cad_point(void* pCad) {
    m_pVoidCad = pCad;
}

/************************************ 键鼠标操作 **************************************/
void ProcessQmlCad2d::touch_pressed(double x, double y)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->touch_pressed(x, y);
}

void ProcessQmlCad2d::touch_release(double x, double y)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->touch_release(x, y);
}

void ProcessQmlCad2d::touch_move(double x, double y)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->touch_move(x, y);
}

void ProcessQmlCad2d::touch_double_pressed()
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->touch_double_pressed();
}

void ProcessQmlCad2d::touch_double_move(double x, double y)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->touch_double_move(x, y);
}

void ProcessQmlCad2d::touch_scale(double distance, double x, double y)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->touch_scale(distance, x, y);
}

void ProcessQmlCad2d::set_cursor(QString path) {
    if (path == "default") {
        this->unsetCursor();
    }
    else {
        this->setCursor(QCursor(QPixmap(path)));
    }
}

void ProcessQmlCad2d::mousePressEvent(QMouseEvent* event)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->mousePressEvent(event);
}

void ProcessQmlCad2d::mouseDoubleClickEvent(QMouseEvent* event)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->mouseDoubleClickEvent(event);
}

void ProcessQmlCad2d::mouseMoveEvent(QMouseEvent* event)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->mouseMoveEvent(event);
}

void ProcessQmlCad2d::mouseReleaseEvent(QMouseEvent* event)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->mouseReleaseEvent(event);
}

void ProcessQmlCad2d::wheelEvent(QWheelEvent* event)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->wheelEvent(event);
}

void ProcessQmlCad2d::hoverEnterEvent(QHoverEvent* event)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    this->forceActiveFocus();
    cad->hoverEnterEvent(event);
}

void ProcessQmlCad2d::hoverMoveEvent(QHoverEvent* event)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->hoverMoveEvent(event);
}

void ProcessQmlCad2d::hoverLeaveEvent(QHoverEvent* event)
{
    //鼠标悬浮离开
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->hoverLeaveEvent(event);
}

void ProcessQmlCad2d::keyPressEvent(QKeyEvent* event)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->keyPressEvent(event);
}

void ProcessQmlCad2d::keyReleaseEvent(QKeyEvent* event)
{
    ProcessCad2D* cad = (ProcessCad2D*)(m_pVoidCad);
    cad->keyReleaseEvent(event);
}
