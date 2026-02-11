#ifndef PROCESSQMLCAD2D
#define PROCESSQMLCAD2D

#include <QQuickPaintedItem>
#include <QHoverEvent>
#include <QPainter>
#include <QCursor>
#include <QPixmap>
#include <QMutex>
#include <QQuickItem>

#include "../../Cad2D/CPP/DataDraw/data_draw.h"
#include "../../Cad2D/CPP/DataSource/data_source.h"
#include "../../Cad2D/CPP/DataOperate/data_operate.h"
class ProcessQmlCad2d : public QQuickPaintedItem
{
    Q_OBJECT
public:
    ProcessQmlCad2d();
    virtual ~ProcessQmlCad2d();

    //私有参数
public:
    QPixmap _show_pic;                 //最终显示出来的图片，由架构调用

    //对外参数
public:
    QString      m_name = "default";   //CAD控件名称，等同于CAD的ID号
    DataOperate* m_operate;            //CAD的键鼠操作对象
    DataDraw* m_draw;               //CAD的数据源头

    void* m_pVoidCad = nullptr;
    //对外接口
    void paint(QPainter* painter);
    Q_INVOKABLE void init(QString strName = "default");
    Q_INVOKABLE void remove_cad(QString strName = "default");

    Q_INVOKABLE void update_size();

    //工具函数
public:
    void set_cad_point(void* pCad);
    Q_PROPERTY(QString name READ getName WRITE setName) //控件名称，即
        QString getName() const { return m_name; }
    void setName(QString n) { m_name = n; }

    //键鼠标操作
public slots:
    Q_INVOKABLE void touch_pressed(double x, double y);      //单指按下
    Q_INVOKABLE void touch_release(double x, double y);      //触摸松开
    Q_INVOKABLE void touch_move(double x, double y);         //单指移动
    Q_INVOKABLE void touch_double_pressed();                 //双指按下
    Q_INVOKABLE void touch_double_move(double x, double y);  //双指移动
    Q_INVOKABLE void touch_scale(double distance, double x, double y); //双指缩放

    void set_cursor(QString path);  //设置CAD控件中的图标外观

public:
    void mousePressEvent(QMouseEvent* event) override;       //鼠标按下
    void mouseDoubleClickEvent(QMouseEvent* event) override; //鼠标双击
    void mouseMoveEvent(QMouseEvent* event) override;        //鼠标按下并移动
    void mouseReleaseEvent(QMouseEvent* event) override;     //鼠标释放
    void wheelEvent(QWheelEvent* event) override;            //滚轮滑动
    void hoverEnterEvent(QHoverEvent* event) override;       //鼠标悬浮进入
    void hoverMoveEvent(QHoverEvent* event) override;        //鼠标悬浮移动
    void hoverLeaveEvent(QHoverEvent* event) override;       //鼠标悬浮离开

    void keyPressEvent(QKeyEvent* event) override;           //键盘按下
    void keyReleaseEvent(QKeyEvent* event) override;         //键盘抬起
};

#endif // PROCESSQMLCAD2D
