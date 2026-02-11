#include "file_mge_draw_2d.h"
//#include "../../CPP/CadMgr2D/CadMgr2D.h"
#include "../file_mge_cad_2d.h"
#include <QtConcurrent>
#include "../DataSource/file_mge_source_2d.h"
FileMgeDataDraw::FileMgeDataDraw(QString id, QString module_id)
    : DataDraw(module_id + id)
{
    _id = id;
    qDebug() << "DataDraw Construct" << _id;

    m_sVisionPos = ""; //重心坐标
    m_sVisionAngle = "";//匹配角度
    m_sVisionWidth = ""; //布料宽
    m_sVisionHeight = ""; //布料高
    m_sVisionResult = ""; //视觉处理结果
}

FileMgeDataDraw::~FileMgeDataDraw()
{
    qDebug() << "DataDraw Release" << _id;
}

void FileMgeDataDraw::handle_cmd(QString cmd)
{
}

void FileMgeDataDraw::init()
{
    // 获取视觉的根目录 （先尝试程序运行根目录，再尝试工程目录）
    QString pathVision = qApp->applicationDirPath() + "/Vision";
    QFileInfo infoVision(pathVision);
    if (infoVision.exists()) {
        m_strVisionPath = pathVision + "/";
    }

    double dPageX = 300, dPageY = 300, dPageZ = 10;
    if (m_source->m_nMachType == 0) { // 白光 雕刻机系统
        int nUseAxisW = m_source->m_nUseAxisW;
        dPageX = m_source->m_dPage_Mach0_0;
        if (nUseAxisW) {
            dPageY = m_source->m_dMaterialDiameter * 3.1415926;
        }
        else {
            dPageY = m_source->m_dPage_Mach0_1;
        }
        dPageZ = m_source->m_dPage_Mach0_2;
    }
    if (dPageX == 0) dPageX = 1000;
    if (dPageY == 0) dPageY = 1500;
    if (dPageZ == 0) dPageZ = 100;

    m_dPageX = dPageX;
    m_dPageY = dPageY;
    m_dPageZ = dPageZ;

    m_nPageX = int(dPageX * DATA_UNIT);
    m_nPageY = int(dPageY * DATA_UNIT);

    m_nShowTakephoto = m_source->m_nShowBkPhoto;
}

void FileMgeDataDraw::paint_front(QPainter* painter, CadPaintPara* pPara)
{
}

void FileMgeDataDraw::paint_after(QPainter* painter, CadPaintPara* pPara)
{
}

/***************************** 自身部分 ******************************/
/** 架构调用的绘制槽函数
 * @brief DataDraw::draw_all
 */
void FileMgeDataDraw::draw_all()
{
    //    if(_draw_state.isFinished()){ //当前空闲，直接启动绘制
    //        //[1] 清空标志
    //        set_ini_para("repaint", "0");
    //        //[2] 开启子线程绘制
    //        _draw_state = QtConcurrent::run(this, &PreviewDataDraw::paint_all);
    //    }
    //    else { //当前繁忙，标记下来，空闲时再画
    //        set_ini_para("repaint", "1");
    //    }
    //    int c0=clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"开始panit_all";
    paint_all();
    //    int c1=clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"显示耗时："<<c1-c0;
}

/** 真正的绘制函数，在子线程绘制
 * @brief DataDraw::paint_all
 */
void FileMgeDataDraw::paint_all()
{
    //[1] 将所有的数据都绘制在一张图片上
    QMutexLocker locker(&m_paint_mutex);//lxz
    //m_paint_mutex.lock();
    m_paint_pic = QPixmap(_width, _height);
    QPainter* painter = new QPainter();
    //    int c0 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"painter->begin";
    painter->begin(&m_paint_pic);
    //[2] 正式地去绘制子类的数据
//    int c11 = clock();
//    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"paint(painter)前" <<c11-c0;
    paint(painter);
    //    int c12 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"paint(painter)后" <<c12-c11;
        //[3] 通知QML部分的CAD将图片绘制出来
    painter->end();
    //    int c1 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"painter->end" <<c1-c0;
    //m_paint_mutex.unlock();
    delete painter;
    emit show_pic();
    //    int c2 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"show_pic()" <<c2-c1;
        //[4] 查看是否需要重绘
//    if (get_ini_para("repaint").toString() == "1") {
//        emit m_source->update();
//    }
    //    int c3 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"是否重绘" <<c3-c2;
}

void FileMgeDataDraw::paint(QPainter* painter)
{
    //    /m_mutex.lock();
    //    int c0 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"paint_ruler前" ;
        // 绘制网板
    paint_ruler(painter);
    //    int c1 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"paint_ruler后"<<c1-c0 ;
    CadPaintPara* paint_para = m_source->paint_para;
    QPen pen = paint_para->m_pen;
    painter->setPen(paint_para->m_pen);
    painter->setTransform(paint_para->m_transform);
    QFont tFont = QFont("Tahoma", 18);
    painter->setFont(tFont);
    // 绘制数据
//    int c2 = clock();
//    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"绘制数据前" <<c2-c1;
    ElementBase::SetCalCompareIndex(0);

    int nDrawLen = m_source->m_DrawList.count();
    for (int i = 0; i < nDrawLen; i++) {
        CDraw* cdraw = m_source->m_DrawList[i];
        if (cdraw != nullptr) {
            continue;
        }
        paint_para->m_nDrawIndex = i + 1;
        cdraw->m_nSortIndex = i + 1;
        if (m_nShowWorkCadType == 0 || m_nShowWorkCadType == 2) {
            cdraw->SetPaintPara(m_source->paint_para);
            DrawCurve(painter, m_source->paint_para, cdraw);
            if (ElementBase::GetShowNum() == 1) {
                //ElementBase * pBase = m_ElementList[0];
                QString str;
                str.setNum(cdraw->m_nSortIndex, 10);
                cdraw->DrawNumber(painter, paint_para, str);
            }
        }
    }

    FileMgeDataSource* t_source = (FileMgeDataSource*)m_source;
    for (int i = 0; i < LAYERNUM; i++) { //12
        int nLen = t_source->m_FillListArr[i].count();
        for (int j = 0; j < nLen; j++) {
            CDraw* tDraw = t_source->m_FillListArr[i][j];

            DrawCurve(painter, m_source->paint_para, tDraw, 1);

            if (CDraw::GetShowJumpPath() == 1) {
                MPoint prePt = tDraw->GetLastPoint();
                if (j < nLen - 1) {
                    MPoint nextPt = t_source->m_FillListArr[i][j + 1]->GetFirstPoint();

                    if (t_source->m_FillListArr[i][j + 1]->m_bFinished == true) {
                        pen.setColor(QColor("blue"));
                        pen.setStyle(Qt::SolidLine);
                        painter->setPen(pen);
                        DrawJumpArrow(painter, prePt.toPoint(), nextPt.toPoint(), paint_para);
                        pen.setColor(QColor("red"));
                        pen.setStyle(Qt::DotLine);
                        painter->setPen(pen);
                        painter->drawLine(QLine(prePt.toPoint(), nextPt.toPoint()));
                    }
                }
            }
        }
        foreach(CDraw * tDraw, t_source->m_LayerGlueListArr[i]) {
            if (m_nShowWorkCadType == 1 || m_nShowWorkCadType == 2) {
                tDraw->SetPaintPara(m_source->paint_para);
                DrawCurve(painter, m_source->paint_para, tDraw);
            }
        }
    }

    paint_append(painter);
    //    int c3 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"绘制数据后"<<c3-c2 ;
    int nGlueMachType = m_source->m_nGlueMachType;
    int nGlueUseVision = m_source->m_nGlueUseVision;
    //视觉模式才显示
    if (nGlueUseVision == 1 && nGlueMachType > 10 && nGlueMachType < 17) {
        painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵(可以理解为从微米坐标变成了都是像素坐标)painter->setPen(0Color(ublacku)):OFont font("Arial"，30):/ 设置字体为 Arial，大小为 20
        //显示视觉处理结果
        QFont font("黑体", 30); // 设置字体为 Arial，大小为 20
        painter->setFont(font);

        //        painter->setPen(QColor("black"));
        //        painter->drawText(QPoint(20,50), "模板名称:"+ m_sVisionModelName);
        if (m_nVisionPartitionSide != -1) {
            painter->setPen(QColor("darkblue"));
            QString sRet = m_nVisionPartitionSide == 0 ? tr("右侧") : tr("左侧");
            painter->drawText(QPoint(40, 80), "请把产品放在:" + sRet);
        }
        if (!m_sVisionResult.isEmpty()) {
            QString scolor = m_sVisionResult == "1" ? "green" : "red";
            painter->setPen(QColor(scolor));
            QString sRet = m_sVisionResult == "1" ? tr("完成OK") : tr("失败NG");
            painter->drawText(QPoint(40, 130), tr("识别:") + sRet);

            QString sRunStd = "";
            QString sDiffArea = "";
            //-1执行失败 0正常 1句柄为空 2匹配失败 3存在异物(视觉循环才启用)
            switch (m_nReturnStd) {
            case -1:
                sRunStd = tr("算法执行异常");
                break;
            case 0:
                sRunStd = tr("");
                if (m_nDiffeArea != -2) {
                    sDiffArea = tr("异物面积:") + QString::number(m_nDiffeArea);
                }
                break;
            case 1:
                sRunStd = tr("模型为空");
                break;
            case 2:
                sRunStd = tr("匹配失败");
                break;
            case 3:
                sRunStd = tr("产品周围存在异物,整理后点【启动】。");
                if (m_nDiffeArea != -2) {
                    sDiffArea = tr("异物面积:") + QString::number(m_nDiffeArea);
                }
                break;
            default:
                break;
            }
            painter->drawText(QPoint(40, 180), sRunStd + sDiffArea);
        }

        //        painter->setPen(QColor("black"));
        //        painter->drawText(QPoint(20,150), "重心坐标(mm):"+ m_sVisionPos);
        //        painter->drawText(QPoint(20,200), "角度(°):"+ m_sVisionAngle);

        //        painter->drawText(QPoint(20,250),"布料宽(mm):"+ m_sVisionWidth);
        //        painter->drawText(QPoint(20,300),"布料高(mm):" + m_sVisionHeight);

        //        painter->drawText(QPoint(20,350), "模板面积(mm²):"+ m_sVisionModelArea);
        //        painter->drawText(QPoint(20,400),"布料面积(mm²):"+ m_sVisionClothArea);
        //        painter->drawText(QPoint(20,450),"差值比例(%):" + m_sVisionAreaPercent);
        //        painter->drawText(QPoint(20,500),"匹配分数:" + m_sVisionScore);

        //        painter->restore();
    }
    //    m_mutex.unlock();
}
/** 绘制辅助图像
 * @brief DataDraw::paint_append
 * @param painter
 */
void FileMgeDataDraw::paint_append(QPainter* painter) {
    // 设置画刷和矩阵
    CadPaintPara* paint_para = m_source->paint_para;
    painter->setPen(paint_para->m_pen);
    painter->setTransform(paint_para->m_transform);
    // 设置字体
    QFont tFont = QFont("Tahoma", 16);//
    painter->setFont(tFont);

    // 绘制临时虚线选中框
    DrawSelectRect(painter);
    // 绘制临时显示图形，比如挪动图形、绘制图形的示意图
    DrawTempCurve(painter);

    // 当图形被选中时，绘制选中的外框图标
    DrawSelCurveRect(painter);

    //绘制辅助显示图标
    DrawAssistImage(painter);
}
/** 绘制CAD上面辅助图标
 * @brief CadMgr2D::DrawAssistImage
 * @param painter
 */
void FileMgeDataDraw::DrawAssistImage(QPainter* painter) {
    int w = int(50 / m_source->paint_para->m_scale);
    int w2 = int(12 / m_source->paint_para->m_scale);
    QRect rcOrigin;
    QRect rcCurPos;
    QRect rcLocation;//定位点
    QRect rcStopPos;//停靠点

    QPoint pt = QPoint(0, 0);
    QPoint lt;
    QPoint rb;
    lt = QPoint(pt.x() - w, pt.y() - w);
    rb = QPoint(pt.x() + w, pt.y() + w);
    rcOrigin = QRect(lt, rb);
    QString str;
    str.setNum(m_source->m_nOrigin);
    str = "origin" + str + ".png";
    str = ":/Image/cad/" + str;
    //    qDebug()<<"str1"<<str;
    painter->drawPixmap(rcOrigin, QPixmap(":/Image/cad/origin0.png"));

    MPoint ptCurCoorPos = GetCurLaserPos();
    lt = QPoint(ptCurCoorPos.x() - w, ptCurCoorPos.y() - w);
    rb = QPoint(ptCurCoorPos.x() + w, ptCurCoorPos.y() + w);
    rcCurPos = QRect(lt, rb);
    str.setNum(0);
    str = "laserpos" + str + ".png";
    str = ":/Image/cad/" + str;
    //    qDebug()<<"str2"<<str;
    //painter->drawPixmap(rcCurPos, QPixmap(":/Image/cad/laserpos1.png"));

    //绘制定位图标
    lt = QPoint(m_ptLocation.x() - w2, m_ptLocation.y() - w2);
    rb = QPoint(m_ptLocation.x() + w2, m_ptLocation.y() + w2);
    rcLocation = QRect(lt, rb);
    painter->drawPixmap(rcLocation, QPixmap(":/Image/cad/location_at.png"));

    //绘制停靠点图标
    lt = QPoint(m_ptStopPos.x() - w2, m_ptStopPos.y() - w2);
    rb = QPoint(m_ptStopPos.x() + w2, m_ptStopPos.y() + w2);
    rcStopPos = QRect(lt, rb);
    painter->drawPixmap(rcStopPos, QPixmap(":/Image/cad/stop_at.png"));
}

void FileMgeDataDraw::DrawCurve(QPainter* painter, CadPaintPara* pPara, CDraw* pDraw, int nfill_line)
{
    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;
        auto items = pGroup->getGroupList();
        foreach(auto tDraw, items) {
            DrawCurve(painter, pPara, tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CPiece* pPiece = (CPiece*)pDraw;
        foreach(auto tDraw, pPiece->m_CurveList) {
            DrawCurve(painter, pPara, tDraw);
        }
    }
    else {
        int nLayer = pDraw->getLayer();
        int nShow = 0;
        int nTechType = 0;
        foreach(auto tNode, FileMgeCad2D::m_pLayerInfo->m_LayerList) {
            if (nLayer == tNode->m_nLayer) {
                nShow = tNode->m_nVisible;
                nTechType = tNode->m_nTechNameType;
                break;
            }
        }
        if (m_nMachineType == 3) { //点胶
            if (nShow == 1) {
                pDraw->Draw(painter, m_source->paint_para);
            }
        }
        else {
            if ((nShow == 1 && (nfill_line == 0 && nTechType != 1)) || (pDraw->getDrawType() == DRAWTYPE_DIB && nShow == 1) || (nShow == 1 && nfill_line == 1 && nTechType == 1)) {
                pDraw->Draw(painter, m_source->paint_para);
            }
        }
    }
}

void FileMgeDataDraw::paint_ruler(QPainter* painter)
{
    CadPaintPara* paint_para = m_source->paint_para;
    // 获取网版幅面的标志点（并将数据坐标转为屏幕显示坐标）
    QPoint ptLeftTop(0, 0);
    QPoint ptRightBottom(paint_para->machine_width_um, paint_para->machine_height_um);
    ptLeftTop = paint_para->m_transform.map(ptLeftTop);
    ptRightBottom = paint_para->m_transform.map(ptRightBottom);

    int nZeroX = ptLeftTop.x();
    int nZeroY = ptLeftTop.y();
    double nPageX = ptRightBottom.x();
    double nPageY = ptRightBottom.y();

    // 绘制幅面的框
    QPen pen;
    pen.setWidth(3);
    painter->setPen(pen);
    int nMinX = nZeroX < nPageX ? nZeroX : nPageX;
    int nMinY = nZeroY < nPageY ? nZeroY : nPageY;
    QRect breadth_rect(nMinX, nMinY, qAbs(int(nPageX - nZeroX)), qAbs(int(nPageY - nZeroY)));
    painter->fillRect(0, 0, int(_width), int(_height), QColor("#d4d4d4"));
    painter->fillRect(breadth_rect, "white");

    //增加图像位置偏移
    if (m_source->m_nMachType == 3) {
        m_dGlueOffsetX = m_source->m_dGlueGridOffsetX;
        m_dGlueOffsetY = m_source->m_dGlueGridOffsetY;
        ptLeftTop = paint_para->m_transform.map(QPoint(m_nPageX - m_dGlueOffsetX, m_dGlueOffsetY));
        ptRightBottom = paint_para->m_transform.map(QPoint(m_dGlueOffsetX, m_nPageY - m_dGlueOffsetY));
    }
    else {
        double dvisionoffsetx = m_source->m_dVisionOffsetX * DATA_UNIT;
        double dvisionoffsety = m_source->m_dVisionOffsetY * DATA_UNIT;

        ptLeftTop = paint_para->m_transform.map(QPoint(2000 + dvisionoffsetx, 2000 + dvisionoffsety));
        ptRightBottom = paint_para->m_transform.map(QPoint(m_nPageX - 2000 + dvisionoffsetx, m_nPageY - 2000 + dvisionoffsety));
    }
    nZeroX = ptLeftTop.x();
    nZeroY = ptLeftTop.y();
    nPageX = ptRightBottom.x();
    nPageY = ptRightBottom.y();
    QRect tcalibrect(nZeroX < nPageX ? nZeroX : nPageX, nZeroY < nPageY ? nZeroY : nPageY, qAbs(int(nPageX - nZeroX)), qAbs(int(nPageY - nZeroY)));

    int nGlueMachType = m_source->m_nGlueMachType;
    int nGlueUseVision = m_source->m_nGlueUseVision;
    int nUseAxisW = m_source->m_nUseAxisW;
    //    int c2 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"显示图像前" ;
    if (m_nShowTakephoto == 1 && nUseAxisW == 0 && (nGlueUseVision == 1 && m_source->m_nMachType == 3 && nGlueMachType > 10 && nGlueMachType < 17)) {
        //        QString strImageMap = m_strVisionPath +"ImageMapped.jpg";
        //        QFile fi(strImageMap);
        //        if(fi.exists()){
        if (!m_cameraImage.isNull()) {
            //           m_cameraImage.load(strImageMap);
            painter->drawImage(tcalibrect, m_cameraImage);
        }
        painter->fillRect(tcalibrect, QColor(255, 255, 255, m_nImageTransparent));
        //        if(m_nShowSrcImage==1){
        //            painter->drawImage(breadth_rect,cad_tool->m_CamerImage);
        //        }else{
        //            painter->drawImage(tcalibrect,m_cameraImage);
                    //m_cameraImage.save("D:/temp111.jpg");
        //        }
        //        painter->fillRect(tcalibrect,QColor(255,255,255,m_nImageTransparent));
    }
    //    int c6 = clock();
    //    qDebug()<<QDateTime::currentDateTime().toString("hh:mm:ss")<<"加载并显示图像后"<<c6-c2 ;

    painter->drawRect(breadth_rect);
    nZeroX += 2; nZeroY += 2; nPageX -= 2; nPageY -= 2;
    // 设置刻度尺从多少像素开始绘制
    int nRulerWidth = 25;
    // 添加刻度尺的背景色
    painter->fillRect(0, 0, _width, nRulerWidth, QColor("#e4e5e7"));
    painter->fillRect(0, 0, nRulerWidth, _height, QColor("#e4e5e7"));
    // 计算间距
    int exp = QString::number(50 / paint_para->m_scale, 'e', 0).split("e").at(1).toInt(); //修改里面的50，可以修改最小间距
    double seg = qPow(10, exp);
    double seg5 = seg * 5;
    double seg10 = seg * 10;
    // 设置画笔
    pen.setWidth(1);
    QPen pen2;
    pen2.setColor("#eaf1f3");
    pen2.setStyle(Qt::DashLine);
    painter->setPen(pen);

    QPointF p1, p2;
    // 处理X轴坐标尺
    if (paint_para->m_mirror == 0 || paint_para->m_mirror == 3) {
        p1 = paint_para->m_transform.inverted().map(QPointF(nRulerWidth, 0));
        p2 = paint_para->m_transform.inverted().map(QPointF(_width, 0));
    }
    else {
        p2 = paint_para->m_transform.inverted().map(QPointF(nRulerWidth, 0));
        p1 = paint_para->m_transform.inverted().map(QPointF(_width, 0));
        int tt = nZeroX;
        nZeroX = nPageX;
        nPageX = tt;
    }
    double x1 = seg + int(p1.x() / seg) * seg; //数据坐标
    double x2 = p2.x();
    double x = x1;

    while (x <= x2) {
        p1 = paint_para->m_transform.map(QPointF(x, 0)); //把图形桌面转化为显示坐标
        int xz = p1.x();
        if (qAbs(x / seg5 - int(x / seg5)) < 0.1) {
            // 绘制整形网格线
            if (nZeroX < xz && xz < nPageX && false) {
                painter->setPen(pen2);
                painter->drawLine(xz, nZeroY, xz, nPageY);
                painter->setPen(pen);
            }
            if (qAbs(x / seg10 - int(x / seg10)) < 0.05) {
                //绘制文字
                painter->drawText(xz + 2, 16, QString("%1").arg(x / DATA_UNIT));
                //绘制长线条
                painter->drawLine(xz, 0, xz, nRulerWidth);
            }
            else {
                //绘制长线条
                painter->drawLine(xz, 12, xz, 25);
            }
        }
        else {
            //绘制短线条
            painter->drawLine(xz, 18, xz, nRulerWidth);
        }
        //刷新数据
        x += seg;
    }

    //处理Y轴坐标尺
    QTransform tf;
    tf.rotate(-90);
    painter->setTransform(tf);
    if (paint_para->m_mirror == 0 || paint_para->m_mirror == 1) {
        p1 = paint_para->m_transform.inverted().map(QPoint(0, nRulerWidth));
        p2 = paint_para->m_transform.inverted().map(QPoint(0, _height));
    }
    else {
        p2 = paint_para->m_transform.inverted().map(QPoint(0, nRulerWidth));
        p1 = paint_para->m_transform.inverted().map(QPoint(0, _height));

        int tt = nZeroY;
        nZeroY = nPageY;
        nPageY = tt;
    }
    double y1 = seg + int(p1.y() / seg) * seg; //数据坐标
    double y2 = p2.y();
    double y = y1;
    while (y <= y2) {
        p1 = paint_para->m_transform.map(QPointF(0, y));
        int yz = -p1.y();
        if (qAbs(y / seg5 - int(y / seg5)) < 0.1) {
            //绘制网格线
            if (nZeroY < -yz && -yz < nPageY && false) {
                painter->setPen(pen2);

                painter->drawLine(yz, nZeroX, yz, nPageX);

                painter->setPen(pen);
            }
            if (qAbs(y / seg10 - int(y / seg10)) < 0.05) {
                //绘制文字
                painter->drawText(yz + 2, 16, QString("%1").arg(y / DATA_UNIT));
                //绘制长线条
                painter->drawLine(yz, 0, yz, nRulerWidth);
            }
            else {
                //绘制长线条
                painter->drawLine(yz, 12, yz, 25);
            }
        }
        else {
            //绘制短线条
            painter->drawLine(yz, 18, yz, nRulerWidth);
        }
        //刷新数据
        y += seg;
    }
}
//绘制整个CAD缩略图
QImage FileMgeDataDraw::GetCadImage() {
    return QImage();
}

void FileMgeDataDraw::SetVisionData(QString cmd)
{
    QStringList slist = cmd.split("##");
    if (slist.at(0) == "VisionData") {
        m_sVisionResult = slist.at(1); //视觉处理结果
        if (slist.count() > 3) {
            m_nReturnStd = slist.at(2).toInt();//运行算法的反馈结果
            m_nDiffeArea = slist.at(3).toInt();//异物面积
        }
        //        m_sVisionModelArea =slist.at(7); //模板面积
        //        m_sVisionClothArea =slist.at(8); //布料面积
        //        m_sVisionAreaPercent =slist.at(9); //布料和模板的面积差值比例
        //        m_sVisionScore = slist.at(10) ;//匹配分数
        //        m_sVisionModelName = slist.at(11); //模板名称
    }
}
