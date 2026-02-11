#include "curveOptimization.h"

//#include "FileHandler.h"
#include "CurveOptm/IDataOutput.h"
#include <DataBasic/CGroup.h>
#include <DataBasic/ElementBezier.h>
#include <DataBasic/ElementPoint.h>
#include <DataBasic/ElementSpline.h>
#include <QThread>
#include "enhanced_logging.h"


//#include <libloaderapi.h>
//#include <fileapi.h>
#define LAYERNUM 24 //图层数量

FiberLaserTech* g_pTechs = nullptr;
LeadSetting* g_pleadSetting = nullptr;
template<typename _Val>
void setBitValue(_Val& __src, char __bit, char __val)
{
    _Val ref = 1;
    ref <<= __bit;
    if (__val == 0)
    {
        if ((__src & ref) == ref)
        {
            __src ^= ref;
        }
    }
    else if (__val == 1)
    {
        if ((__src & ref) == 0)
        {
            __src ^= ref;
        }
    }
    else
    {
        __src ^= ref;
    }
}

//HMODULE g_module = NULL;
//void findModule()
//{
//    if (!g_module)
//    {
//        WCHAR curPath[MAX_PATH];
//        GetModuleFileNameW(NULL, curPath, MAX_PATH);
//        std::wstring exePath = curPath;
//        auto idx = exePath.find_last_of(L'\\');
//        exePath.erase(exePath.begin() + idx, exePath.end());
//        exePath.append(L"\\Libs");

//        if (!isDirExists(exePath))//工程
//        {
//            for (int i = 0; i < 4; ++i)
//            {
//                idx = exePath.find_last_of(L'\\');
//                exePath.erase(exePath.begin() + idx, exePath.end());
//            }
//            exePath.append(L"\\DataAlgorithm\\Libs\\release\\FileHandler.dll");
//        }
//        else//发布
//        {
//            exePath.append(L"\\FileHandler.dll");
//        }
//        g_module = LoadLibraryW(exePath.c_str());
//    }
//    if (!g_module)
//    {
//        g_module = LoadLibraryA("c:\\RDTECH\\FileHandler.dll");
//    }
//}

FILE_OUTPUT::Point normalize(const FILE_OUTPUT::Point vector)
{
    double deltaX = vector.x;
    double deltaY = vector.y;
    double squareX = deltaX * deltaX;
    double squareY = deltaY * deltaY;
    double len = sqrt(squareX + squareY);

    return FILE_OUTPUT::Point{ vector.x / len, vector.y / len };
}

FILE_OUTPUT::Point scale(const FILE_OUTPUT::Point vector, double s)
{
    return FILE_OUTPUT::Point{ vector.x * s, vector.y * s };
}

// 计算叉积
double crossProduct(FILE_OUTPUT::Point p1, FILE_OUTPUT::Point  p2)
{
    auto result = p1.x * p2.y - p2.x * p1.y;
    return result;
}

FILE_OUTPUT::Point rotate90CCW(const FILE_OUTPUT::Point vec)
{
    return FILE_OUTPUT::Point{ -vec.y, vec.x };
}

FILE_OUTPUT::Point rotate90CW(const FILE_OUTPUT::Point vec)
{
    return FILE_OUTPUT::Point{ vec.y, -vec.x };
}

FILE_OUTPUT::Point calcArcMidPt(const FILE_OUTPUT::Section& section)
{
    double tol = 1e-6;
    auto inputCenter = section.center;
    auto inputStart = section.start;
    auto inputEnd = section.end;
    auto inputR = std::sqrt(std::pow(inputStart.x - inputCenter.x, 2) + std::pow(inputStart.y - inputCenter.y, 2));

    FILE_OUTPUT::Point stringMidPt{ (inputStart.x + inputEnd.x) / 2, (inputStart.y + inputEnd.y) / 2 };
    bool ccw = (section.pathType - 1) == 1;

    // half circle
    if (abs(stringMidPt.x - inputCenter.x) < tol && abs(stringMidPt.y - inputCenter.y) < tol)
    {
        FILE_OUTPUT::Point inputMid;

        FILE_OUTPUT::Point pcToStartVec{ inputStart.x - inputCenter.x, inputStart.y - inputCenter.y };
        auto rotatedVec = ccw ? rotate90CCW(pcToStartVec) : rotate90CW(pcToStartVec);

        inputMid.x = inputCenter.x + rotatedVec.x;
        inputMid.y = inputCenter.y + rotatedVec.y;

        return inputMid;
    }

    FILE_OUTPUT::Point vector{ stringMidPt.x - inputCenter.x, stringMidPt.y - inputCenter.y };
    FILE_OUTPUT::Point normVec = normalize(vector);
    FILE_OUTPUT::Point scaledVec = scale(normVec, inputR);
    FILE_OUTPUT::Point inputMid{ inputCenter.x + scaledVec.x, inputCenter.y + scaledVec.y };
    FILE_OUTPUT::Point startToMidVec{ inputMid.x - inputStart.x, inputMid.y - inputStart.y };
    FILE_OUTPUT::Point midToEndVec{ inputEnd.x - inputMid.x, inputEnd.y - inputMid.y };
    double val = crossProduct(startToMidVec, midToEndVec);
    if ((ccw && val < 0) || (!ccw && val > 0))
    {
        scaledVec.x *= -1;
        scaledVec.y *= -1;

        inputMid.x = inputCenter.x + scaledVec.x;
        inputMid.y = inputCenter.y + scaledVec.y;
    }

    return inputMid;
}

QString wstrToQString(const std::wstring& __wstr)
{
    QString retStr;
    for (const auto& wch : __wstr)
    {
        retStr.push_back(QChar(wch));
    }
    return retStr;
}

int transferDataUint(double __value)
{
    int ret = __value * DATA_UNIT;
    double ceilling = ret + 1;
    if (fabs(__value * DATA_UNIT - ceilling) < 1e-6) ret = ceilling;
    return ret;
}

namespace
{
	// RGB颜色转DXF标准颜色值的函数
	int RgbToDxfColorValue(int r, int g, int b) {
		// DXF标准颜色数值对照表
		struct DxfColor {
			int value;  // DXF颜色数值
			int r, g, b;
		};

		static const DxfColor dxfColors[] = {
			{250, 0, 0, 0},       // 黑色
			{3, 0, 255, 0},       // 绿色
			{1, 255, 0, 0},       // 红色
			{15, 165, 42, 42},    // 棕色
			{2, 255, 255, 0},     // 黄色
			{4, 0, 255, 255},     // 青色
			{6, 255, 0, 255},     // 洋红
			{8, 128, 128, 128},   // 灰色
			{5, 0, 0, 255},       // 蓝色
			{163, 173, 216, 230}, // 浅蓝色
			{121, 144, 238, 144}, // 浅绿色
			{131, 224, 255, 255}, // 浅青色
			{23, 255, 114, 114},  // 浅红色
			{221, 255, 182, 193}, // 浅洋红色
			{252, 211, 211, 211}, // 浅灰色
			{7, 255, 255, 255},   // 白色
			// 可以添加更多标准颜色...
		};

		// 找到最接近的颜色
		int bestValue = 7; // 默认白色
		int minDistance = INT_MAX;

		for (const auto& dxfColor : dxfColors) {
			int distance = abs(r - dxfColor.r) + abs(g - dxfColor.g) + abs(b - dxfColor.b);
			if (distance < minDistance) {
				minDistance = distance;
				bestValue = dxfColor.value;
			}
		}

		return bestValue;
	}
}

ElementBase* secToElePtr(const FILE_OUTPUT::Section& sec)
{
    ElementBase* ret = nullptr;
    MPoint point;
    int iPathType = sec.pathType;
    bool isMirco = false;
    bool isRingCut = false;
    bool isOverCut = false;
    if (iPathType >= 10 && iPathType < 100) isMirco = true;
    if (iPathType >= 200 && iPathType < 1000) isOverCut = true;
    if (iPathType >= 100 && iPathType < 200) isRingCut = true;
    iPathType %= 10;
    auto pathType = (FILE_OUTPUT::PathType)iPathType;
    if (pathType == FILE_OUTPUT::PathType::LINE)
    {
        auto pPolyline = new ElementPolyline();
        point.rx() = transferDataUint(sec.start.x);
        point.ry() = transferDataUint(sec.start.y);
        pPolyline->AddPoint(point);
        point.rx() = transferDataUint(sec.end.x);
        point.ry() = transferDataUint(sec.end.y);
        pPolyline->AddPoint(point);
        ret = pPolyline;
    }
    else if (pathType == FILE_OUTPUT::PathType::CLOCKWISE_ARC ||
             pathType == FILE_OUTPUT::PathType::COUNTER_CLOCKWISE_ARC)
    {

        auto& edge = sec;

        auto pArc = new ElementArc();
        pArc->m_bFinished = false;
        pArc->setDirty(true);

        MPoint ps{ (int)(transferDataUint(edge.start.x)), (int)(transferDataUint(edge.start.y)) };
        pArc->setStart(ps);

        MPoint pe{ (int)(transferDataUint(edge.end.x)), (int)(transferDataUint(edge.end.y)) };
        pArc->setEnd(pe);

        MPoint pc{ (int)(transferDataUint(edge.center.x)), (int)(transferDataUint(edge.center.y)) };
        pArc->setCenter(pc);

        pArc->setCCW((pathType - 1) == 1);

        double r = std::sqrt(std::pow(ps.x() - pc.x(), 2) + std::pow(ps.y() - pc.y(), 2));
        pArc->setRadius(r);

        FILE_OUTPUT::Point inputMid = calcArcMidPt(sec);

        MPoint mid(transferDataUint(inputMid.x), transferDataUint(inputMid.y));
        pArc->setMiddle(mid);

        pArc->setDirty(false);

        ((ElementBase*)pArc)->setTechType(sec.shortRadius);
        if (((ElementBase*)pArc)->getTechType() == TECH_NONE) ((ElementBase*)pArc)->setTechType(TECH_MOVE);

        pArc->m_bFinished = true;
        ret = pArc;
    }
    else if (pathType == FILE_OUTPUT::PathType::BEZIER)
    {
        auto pBezier = new ElementBezier();
        for (size_t k = 0; k < 4; ++k)
        {
            point.rx() = transferDataUint(sec.controls[k].x);
            point.ry() = transferDataUint(sec.controls[k].y);
            pBezier->m_BezierPoints.push_back(point);
        }
        ret = pBezier;
    }
    else if (pathType == FILE_OUTPUT::PathType::DOT)
    {
        auto pPoint = new ElementPoint();
        pPoint->m_point.rx() = transferDataUint(sec.start.x);
        pPoint->m_point.ry() = transferDataUint(sec.start.y);
        pPoint->setTechType(TECH_COLDPOINT);
        ret = pPoint;
    }
    else if (pathType == FILE_OUTPUT::PathType::CIRCLE)
    {
        auto& edge = sec;
        double r = transferDataUint(edge.longRadius);
        MPoint pc{ (int)(transferDataUint(edge.center.x)), (int)(transferDataUint(edge.center.y)) };
        MPoint ps{ (int)(pc.x() + r), (int)(pc.y()) };

        auto pCircle = new ElementCircle();
        pCircle->setCenter(pc);
        pCircle->setStart(ps);
        pCircle->setRadius(r);
        ((ElementBase*)pCircle)->setTechType(sec.shortRadius);
        ret = pCircle;
    }
    ret->setTechType(TECH_NONE);
    if (isMirco) ret->setTechType(TECH_MICRO);
    if (isRingCut) ret->setTechType(TECH_RING_CUT);
    if (isOverCut) ret->setTechType(TECH_OVERCUT);
    return ret;
}

void CurveOptm::convertData(uint64_t iFrom, QList<CDraw*>& to, FiberLaserTech* pTech)
{
    LOG_INFO("convertData called with iFrom: " << iFrom);
    
    FileData* from = (FileData*)iFrom;
    if (!from) {
        LOG_ERROR("FileData pointer is null");
        return;
    }
    
    for (auto& draw : to)
    {
        delete draw;
        draw = nullptr;
    }
    to.clear();

    MPoint point;
    Curve* pCurve = nullptr;
    int nLayer = 0;
    QString strColor;
    ElementText* pText = nullptr;
    QList<ElementBase*> leadInList;//存放引线
    size_t tCount = from->entities.size();
    for (size_t i = 0; i < tCount; ++i)
    {
        pCurve = new Curve();//新建图元
        if (!pCurve) {
            LOG_ERROR("Failed to create Curve object at index " << i);
            continue;
        }
        
        nLayer = from->entities[i].layer % LAYERNUM;
        strColor = CDraw::GetCadColor(nLayer).name();

        //文字
        if (!from->entities[i].text.empty())
        {
            pText = new ElementText();
            pText->m_strText = wstrToQString(from->entities[i].text);
            pText->m_ptCenter.rx() = transferDataUint(from->entities[i].textPos.x);
            pText->m_ptCenter.ry() = transferDataUint(from->entities[i].textPos.y);
            pText->m_nTextHeigth = from->entities[i].textHeight;
            pText->m_dAngle = from->entities[i].textAngle;  // 设置文字旋转角度
            pText->m_bPathDirty = true;
            pText->BuildTextPath();
            pText->TextToDraw(1);
            pCurve->GetEleList().append((ElementBase*)pText);
        }
        else
        {
            for (size_t j = 0; j < from->entities[i].sections.size(); ++j)
            {
                auto pElementBase = secToElePtr(from->entities[i].sections[j]);
                int pathType = from->entities[i].sections[j].pathType;
                if (pathType >= 2000)// 如果是引出线
                {
                    pElementBase->setTechType(TECH_LEADOUT);
                    pCurve->GetEleList().back()->appendLeadOut(pElementBase);
                }
                else if (pathType >= 1000)// 如果是引入线
                {
                    pElementBase->setTechType(TECH_LEADIN);
                    leadInList.push_back(pElementBase);
                }
                else// 正常线
                {
                    if (!leadInList.empty())
                    {
                        pElementBase->appendLeadIn(leadInList);
                        leadInList.clear();
                    }
                    pCurve->append(pElementBase);
                }
            }
            if (pTech)
            {
                ((CDraw*)pCurve)->setFiberLaserTech (*(pTech + i));
            }
            //添加内外膜属性
            if (from->entities[i].color == 1)
            {
                pCurve->setCharValue("m_cLeaderLineDir", 0x01, 0);//阴切
            }
            else
            {
                pCurve->setCharValue("m_cLeaderLineDir", 0x03, 0);//阳切
            }
        }

        pCurve->SetDrawPen(strColor, nLayer);//设置图元颜色
        to.append((CDraw*)pCurve);
    }
}

void CurveOptm::transSec(ElementBase* sec, void* pEntity)
{
    if (!sec) {
        LOG_ERROR("ElementBase pointer is null");
        return;
    }
    if (!pEntity) {
        LOG_ERROR("Entity pointer is null");
        return;
    }
    
    auto& entity = *((FILE_OUTPUT::Entity*)pEntity);
    FILE_OUTPUT::Section section;

    if (sec->getElementType() == ELEMENT_POLYLINE)//直线
    {
        section.pathType = FILE_OUTPUT::LINE;
        if (((ElementPolyline*)sec)->GetPtListCount() > 1)
        {
            bool firstPoint = true;
            double prevX = 0.0;
            double prevY = 0.0;
            MPoint point;
            for (int i = 0; i < ((ElementPolyline*)sec)->GetPtListCount(); ++i)
            {
                point = ((ElementPolyline*)sec)->GetPtListNode(i);
                if (firstPoint)
                {
                    prevX = point.rx() / DATA_UNIT;
                    prevY = point.ry() / DATA_UNIT;
                }
                else
                {
                    section.start.x = prevX;
                    section.start.y = prevY;
                    section.end.x = point.rx() / DATA_UNIT;
                    section.end.y = point.ry() / DATA_UNIT;
                    prevX = section.end.x;
                    prevY = section.end.y;
                    section.shortRadius = ((ElementBase*)sec)->getTechType();
                    section.controls[0].x = ((ElementPolyline*)sec)->GetPtListNode(i - 1).m_TechInfoList[0];
                    entity.sections.push_back(section);
                }
                firstPoint = false;
            }
        }
    }
    else
    {
        if (sec->getElementType() == ELEMENT_ARC)//圆弧
        {
            section.pathType = FILE_OUTPUT::CLOCKWISE_ARC;
            if (((ElementArc*)sec)->getCCW()) section.pathType = FILE_OUTPUT::COUNTER_CLOCKWISE_ARC;
            section.start.x = ((ElementArc*)sec)->getStart().rx() / DATA_UNIT;
            section.start.y = ((ElementArc*)sec)->getStart().ry() / DATA_UNIT;
            section.end.x = ((ElementArc*)sec)->getEnd().rx() / DATA_UNIT;
            section.end.y = ((ElementArc*)sec)->getEnd().ry() / DATA_UNIT;
            section.center.x = ((ElementArc*)sec)->getCenter().rx() / DATA_UNIT;
            section.center.y = ((ElementArc*)sec)->getCenter().ry() / DATA_UNIT;
            section.controls[0].x = ((ElementArc*)sec)->getStart().m_TechInfoList[0];
        }
        else if (sec->getElementType() == ELEMENT_SPLINE)//样条
        {
            section.pathType = FILE_OUTPUT::LINE;
            if (((ElementSpline*)sec)->m_BasePointList.size() > 1)
            {
                bool firstPoint = true;
                double prevX = 0.0;
                double prevY = 0.0;
                MPoint point;
                for (int i = 0; i < ((ElementSpline*)sec)->m_BasePointList.size(); ++i)
                {
                    point = ((ElementSpline*)sec)->m_BasePointList[i];
                    if (firstPoint)
                    {
                        prevX = point.rx() / DATA_UNIT;
                        prevY = point.ry() / DATA_UNIT;
                    }
                    else
                    {
                        section.start.x = prevX;
                        section.start.y = prevY;
                        section.end.x = point.rx() / DATA_UNIT;
                        section.end.y = point.ry() / DATA_UNIT;
                        prevX = section.end.x;
                        prevY = section.end.y;
                        section.shortRadius = ((ElementBase*)sec)->getTechType();
                        section.controls[0].x = ((ElementSpline*)sec)->m_BasePointList[i - 1].m_TechInfoList[0];
                        entity.sections.push_back(section);
                    }
                    firstPoint = false;
                }
            }
        }
        else if (sec->getElementType() == ELEMENT_POINT)//点
        {
            section.pathType = FILE_OUTPUT::DOT;
            section.start.x = ((ElementPoint*)sec)->m_point.rx() / DATA_UNIT;
            section.start.y = ((ElementPoint*)sec)->m_point.ry() / DATA_UNIT;
            section.end = section.start;
            section.controls[0].x = ((ElementPoint*)sec)->m_point.m_TechInfoList[0];
        }
        else if (sec->getElementType() == ELEMENT_CIRCLE)//整圆
        {
            section.pathType = FILE_OUTPUT::CIRCLE;
            section.center.x = ((ElementCircle*)sec)->getCenter().rx() / DATA_UNIT;
            section.center.y = ((ElementCircle*)sec)->getCenter().ry() / DATA_UNIT;
            section.longRadius = ((ElementCircle*)sec)->getRadius() / DATA_UNIT;
            section.shortRadius = section.longRadius;
            section.start.x = ((ElementCircle*)sec)->getStart().rx() / DATA_UNIT;
            section.start.y = ((ElementCircle*)sec)->getStart().ry() / DATA_UNIT;
            section.end.x = section.start.x;
            section.end.y = section.start.y;
            section.controls[0].x = ((ElementCircle*)sec)->getStart().m_TechInfoList[0];
        }
        else if (sec->getElementType() == ELEMENT_ELLIPSE)//椭圆
        {
            auto pEllipse = ((ElementEllipse*)sec);
            QList<ElementBase*> arcs = pEllipse->getArcList();

            for (const auto& arc : arcs)
            {
                section.pathType = FILE_OUTPUT::CLOCKWISE_ARC;
                if (((ElementArc*)arc)->getCCW()) section.pathType = FILE_OUTPUT::COUNTER_CLOCKWISE_ARC;
                section.start.x = ((ElementArc*)arc)->getStart().rx() / DATA_UNIT;
                section.start.y = ((ElementArc*)arc)->getStart().ry() / DATA_UNIT;
                section.end.x = ((ElementArc*)arc)->getEnd().rx() / DATA_UNIT;
                section.end.y = ((ElementArc*)arc)->getEnd().ry() / DATA_UNIT;
                section.center.x = ((ElementArc*)arc)->getCenter().rx() / DATA_UNIT;
                section.center.y = ((ElementArc*)arc)->getCenter().ry() / DATA_UNIT;
                section.controls[0].x = ((ElementArc*)arc)->getStart().m_TechInfoList[0];
                entity.sections.push_back(section);
            }
            if (!entity.sections.empty()) entity.sections.pop_back();
        }
        section.shortRadius = ((ElementBase*)sec)->getTechType();
        entity.sections.push_back(section);
    }
}

void CurveOptm::curveToEnt(CDraw* ent, FileData* to)
{
    if (!ent) {
        LOG_ERROR("CDraw pointer is null");
        return;
    }
    if (!to) {
        LOG_ERROR("FileData pointer is null");
        return;
    }
    
    LOG_INFO("curveToEnt processing draw object");
    
    FILE_OUTPUT::Entity entity;
    FILE_OUTPUT::Section section;
    int pathType = 0;

    entity.layer = ent->getLayer();
    
    // 将颜色转换为DXF颜色值
    auto color = ent->getColor();
    entity.color = RgbToDxfColorValue(color.red(), color.green(), color.blue());

    auto tech = ((Curve*)ent)->getFiberLaserTech();

    if (tech.m_cLeaderLineDir == 0)
    {
        //entity.color = ((Curve*)ent)->iParentLevel;
    }
    else
    {
        entity.color = -3;
        if (tech.m_cLeaderLineDir == 1)
        {
            entity.color = -2;
        }
    }

    entity.sections.clear();
    auto pCurve = dynamic_cast<Curve*>(ent);

    QList<ElementBase*> eles;
    if (pCurve)
    {
        LOG_INFO("Processing curve with element list size: " << eles.size());
        
        pCurve->standardizeEleList();
        eles = pCurve->GetEleList();

        for (const auto& sec : eles)
        {
            if (!sec)
            {
                LOG_WARNING("Null element in curve list");
                continue;
            }

            auto leads = sec->getLeadInElements();
            for (const auto& lead : leads)
            {
                if (!lead)
                {
                    LOG_WARNING("Null lead-in element");
                    continue;
                }

                transSec(lead, &entity);
                if (!entity.sections.empty())
                {
                    pathType = entity.sections.back().pathType;
                    pathType += 1000;
                    entity.sections.back().pathType = (FILE_OUTPUT::PathType)pathType;
                }
            }

            if (sec->getElementType() == ELEMENT_TEXT)
            {
                // 文字类型现在使用 m_TextPath 保存，不再支持此处理
                LOG_INFO("TEXT element now uses m_TextPath, skipping legacy processing");
                continue;
            }
            else
            {
                transSec(sec, &entity);
                if (!entity.sections.empty())
                {
                    pathType = entity.sections.back().pathType;
                    if (sec->getTechType() == TECH_MICRO) pathType += 10;
                    else if (sec->getTechType() == TECH_OVERCUT) pathType += 200;
                    else if (sec->getTechType() == TECH_RING_CUT) pathType += 100;
                    if (sec->getElementType() == ELEMENT_POINT) pathType += 300;
                    entity.sections.back().pathType = (FILE_OUTPUT::PathType)pathType;
                }

                if (!sec->getLeadOutElements().empty())
                {
                    LOG_INFO("Processing lead-out elements");
                    auto leads = sec->getLeadOutElements();

                    for (const auto& lead : leads)
                    {
                        if (!lead)
                        {
                            LOG_WARNING("Null lead-out element");
                            continue;
                        }

                        transSec(lead, &entity);
                        if (!entity.sections.empty())
                        {
                            pathType = entity.sections.back().pathType;
                            pathType += 2000;
                            entity.sections.back().pathType = (FILE_OUTPUT::PathType)pathType;
                        }
                    }
                }
            }
        }
    }

    if (!entity.sections.empty())
    {
        to->entities.push_back(entity);
    }
}

void CurveOptm::convertData(const QList<CDraw*>& from, FileData* to)
{
    if (!to) {
        LOG_ERROR("FileData pointer is null");
        return;
    }
    
    LOG_INFO("convertData called with " << from.size() << " draw objects");
    
    for (const auto& ent : from)
    {
        if (!ent) {
            LOG_WARNING("Null draw object in list");
            continue;
        }
        
        if (ent->getDrawType() == DRAWTYPE_GROUP)
        {
            auto groupList = ((CGroup*)ent)->getGroupList();
            convertData(groupList, to);
        }
        else if (ent->getDrawType() == DRAWTYPE_PIECE)
        {
            convertData(((CPiece*)ent)->m_CurveList, to);
        }
        else
        {
            curveToEnt(ent, to);
        }
    }
}

uint64_t CurveOptm::convertData(const QList<CDraw*>& from)
{
    LOG_INFO("convertData (return pointer) called with " << from.size() << " draw objects");
    
    if (m_pFileData != nullptr) {
        LOG_INFO("Deleting previous FileData");
        delete m_pFileData;
    }
    
    m_pFileData = new FileData();
    if (!m_pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return 0;
    }
    
    for (const auto& ent : from)
    {
        if (!ent) {
            LOG_WARNING("Null draw object in list");
            continue;
        }
        
        if (ent->getDrawType() == DRAWTYPE_GROUP)
        {
            auto groupList = ((CGroup*)ent)->getGroupList();
            convertData(groupList, m_pFileData);
            ((CGroup*)ent)->setGroupList(groupList);
        }
        else if (ent->getDrawType() == DRAWTYPE_PIECE)
        {
            convertData(((CPiece*)ent)->m_CurveList, m_pFileData);
        }
        else
        {
            curveToEnt(ent, m_pFileData);
        }
    }
    
    LOG_INFO("convertData completed, entity count: " << m_pFileData->entities.size());
    return (uint64_t)m_pFileData;
}

CurveOptm::~CurveOptm()
{
    if (m_pFileData != nullptr)
    {
        delete m_pFileData;
    }
}

void CurveOptm::IOpenFile(const wchar_t* filePath, bool lineArcs, double epsilon, int nDefaultUint, double jointTol)
{
    if (!filePath) {
        LOG_ERROR("File path is null");
        return;
    }
    
    LOG_INFO("IOpenFile called with path");
    openFile(filePath, lineArcs, epsilon, nDefaultUint, jointTol);
}

uint64_t CurveOptm::IGetFileData(QList<CDraw*>& retData)
{
    LOG_INFO("IGetFileData called");
    
    uint64_t ret = getFileData();
    if (ret != 0)
    {
        LOG_INFO("File data retrieved successfully");
        convertData(ret, retData);
    }
    else
    {
        LOG_WARNING("Failed to retrieve file data");
    }
    return ret;
}

void CurveOptm::ISaveFile(const wchar_t* filePath, const QList<CDraw*>& tSelList)
{
    if (!filePath) {
        LOG_ERROR("File path is null");
        return;
    }
    
    LOG_INFO("ISaveFile called with path, object count: " << tSelList.size());
    
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return;
    }
    
    convertData(tSelList, pFileData);
    saveFile(filePath, (uint64_t)pFileData);
    delete pFileData;
    
    LOG_INFO("ISaveFile completed");
}

QList<MPoint> CurveOptm::checkCross(const QList<CDraw*>& tSelList)
{
    LOG_INFO("checkCross called with " << tSelList.size() << " objects");
    
    QList<MPoint> retPointList;

    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return retPointList;
    }
    
    convertData(tSelList, pFileData);

    FileData* ret = (FileData*)(ICheckCross((uint64_t)pFileData));
    if (!ret) {
        LOG_ERROR("ICheckCross returned null");
        delete pFileData;
        return retPointList;
    }
    
    delete pFileData;

    LOG_INFO("Found " << ret->entities.size() << " intersection points");
    
    for (uint64_t i = 0; i < ret->entities.size(); ++i)
    {
        retPointList.push_back(MPoint(transferDataUint(ret->entities[i].sections[0].start.x), transferDataUint(ret->entities[i].sections[0].start.y)));
    }

    return retPointList;
}

void CurveOptm::ICurveSmoothingSetting(int nSmoothType, double dSmoothPrecision, double dSmoothLmtAngle, double dLongLineLength, double nPolySmoothTimes)
{
    curveSmoothingSetting(nSmoothType, dSmoothPrecision, dSmoothLmtAngle, dLongLineLength, nPolySmoothTimes);
}

void CurveOptm::ICurveSmoothing(const QList<CDraw*>& tSelList)
{
    LOG_INFO("tSelList size: " << tSelList.size());
    
    if (tSelList.isEmpty()) {
        LOG_WARNING("tSelList is empty");
        return;
    }
    
    g_pTechs = new FiberLaserTech[tSelList.size()];
    
    for (int i = 0; i < tSelList.size(); ++i)
    {
        if (!tSelList[i]) {
            LOG_WARNING("tSelList[" << i << "] is null");
            continue;
        }
        g_pTechs[i] = tSelList[i]->getFiberLaserTech();
    }
    
    FileData* pFileData = new FileData();
    
    convertData(tSelList, pFileData);
    curveSmoothing((uint64_t)pFileData);
    delete pFileData;
}

uint64_t CurveOptm::ICurveSmoothProgress(QList<CDraw*>& retData)
{
    uint64_t retProg = 0;
    retProg = curveSmoothingProgress();
    if (retProg > 100)
    {
        convertData(retProg, retData, g_pTechs);
        if (g_pTechs) delete[] g_pTechs;
    }
    return retProg;
}

void CurveOptm::IRmvDupSetting(double dClearRepeatMaxDist)
{
    removeDuplicated(dClearRepeatMaxDist);
}

void CurveOptm::IRmvDup(const QList<CDraw*>& tSelList)
{
    FileData* pFileData = new FileData();
    convertData(tSelList, pFileData);
    rmvDup((uint64_t)pFileData);
    delete pFileData;
}

uint64_t CurveOptm::IRmvDupProgress(QList<CDraw*>& retData)
{
    uint64_t retProg = 0;
    retProg = rmvDupProgress();
    if (retProg > 100)
    {
        convertData(retProg, retData);
    }
    return retProg;
}

void CurveOptm::IAddLead(const QList<CDraw*>& tSelList, bool addToStart)
{
    LOG_INFO("IAddLead called with " << tSelList.size() << " objects, addToStart: " << addToStart);
    
    int drawCount = 0;
    for (const auto& ent : tSelList)
    {
        if (!ent) {
            LOG_WARNING("Null draw object in tSelList");
            continue;
        }
        
        if (ent->getDrawType() == DRAWTYPE_GROUP)
        {
            auto groupList = ((CGroup*)ent)->getGroupList();
            drawCount += groupList.size();
        }
        else if (ent->getDrawType() == DRAWTYPE_PIECE)
        {
            drawCount += ((CPiece*)ent)->m_CurveList.size();
        }
        else
        {
            drawCount += 1;
        }
    }

    LOG_INFO("Total draw count: " << drawCount);
    
    g_pTechs = new FiberLaserTech[drawCount];
    if (!g_pTechs) {
        LOG_ERROR("Failed to allocate FiberLaserTech array");
        return;
    }
    
    g_pleadSetting = new LeadSetting[drawCount];
    if (!g_pleadSetting) {
        LOG_ERROR("Failed to allocate LeadSetting array");
        delete[] g_pTechs;
        return;
    }

    uint8_t bitValue[16]{ 0 };
    unsigned short ref = 0;
    for (int i = 0; i < tSelList.size(); ++i)
    {
        if (!tSelList[i]) {
            LOG_WARNING("Null tSelList[" << i << "]");
            continue;
        }
        
        g_pTechs[i] = tSelList[i]->getFiberLaserTech();
        memset(bitValue, 0, sizeof(bitValue));
        ref = 1;
        for (size_t j = 0; j < sizeof(bitValue); ++j)
        {
            bitValue[j] = (ref & tSelList[i]->getFiberLaserTech().m_sBitLeadLineFunc) == ref;
            ref <<= 1;
        }
        if (bitValue[15] == 0)
        {
            bitValue[14] = 0;
            bitValue[13] = 0;
            bitValue[11] = 0;
            bitValue[10] = 0;
        }
        g_pleadSetting[i].leadInType = 0;
        if (bitValue[13] == 1)
        {
            setBitValue(g_pleadSetting[i].leadInType, 0, 1);
        }
        if (bitValue[14] == 1)
        {
            setBitValue(g_pleadSetting[i].leadInType, 1, 1);
        }
        g_pleadSetting[i].leadOutType = 0;
        if (bitValue[10] == 1)
        {
            setBitValue(g_pleadSetting[i].leadOutType, 0, 1);
        }
        if (bitValue[11] == 1)
        {
            setBitValue(g_pleadSetting[i].leadOutType, 1, 1);
        }
        g_pleadSetting[i].leadOutOffLight = bitValue[9];

        auto tech = tSelList[i]->getFiberLaserTech();
        g_pleadSetting[i].leadInLineLength = tech.m_fImportLeadLen;
        g_pleadSetting[i].leadInLineAngle = tech.m_fImportLeadAngle;
        g_pleadSetting[i].leadInArcRadius = tech.m_fImportLeadRadius;
        g_pleadSetting[i].leadInCircle = 0.0;
        if (bitValue[12]) g_pleadSetting[i].leadInCircle = tech.m_fImportHoleRadius;

        g_pleadSetting[i].leadOutLineLength = tech.m_fExportLeadLen;
        g_pleadSetting[i].leadOutLineAngle = tech.m_fExportLeadAngle;
        g_pleadSetting[i].leadOutArcRadius = tech.m_fExportLeadRadius;

        if (bitValue[8])
        {
            if (bitValue[7] == 0) g_pleadSetting[i].leadInPos = 101;
            else g_pleadSetting[i].leadInPos = 102;
        }

        if (bitValue[6])
        {
            g_pleadSetting[i].leadInPos = tech.m_fLeadPosRate * 100;
        }
        if (bitValue[5])
        {
            g_pleadSetting[i].leadInPos = 103;
        }
        if (addToStart) g_pleadSetting[i].leadInPos = 0;
        g_pleadSetting[i].activatedOnClosedCurve = bitValue[4];
        g_pleadSetting[i].checkCross = bitValue[2];
        g_pleadSetting[i].adjustLength = 1;
        if (bitValue[1]) g_pleadSetting[i].activatedType = 2;
        if (bitValue[3]) g_pleadSetting[i].activatedType = 1;
        if (bitValue[1] && bitValue[3]) g_pleadSetting[i].activatedType = 0;
    }
    if (drawCount != tSelList.size())
    {
        for (int i = 1; i < drawCount; ++i)
        {
            g_pTechs[i] = g_pTechs[0];
            g_pleadSetting[i] = g_pleadSetting[0];
        }
    }

    //判断内外膜
    if (/*leadMode == 1 && */bitValue[0] == 1)
    {
        //            ContourHierarchy contourHierarchy;
        //            contourHierarchy.sort(tSelList);
        g_pleadSetting[0].adjustPos = 1;
    }

    //转换数据
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        if (g_pTechs) delete[] g_pTechs;
        if (g_pleadSetting) delete[] g_pleadSetting;
        return;
    }
    
    convertData(tSelList, pFileData);

    //添加引线
    addLeadSetting((uint64_t)g_pleadSetting);
    addLead((uint64_t)pFileData);

    delete pFileData;
    LOG_INFO("IAddLead completed");
}

uint64_t CurveOptm::IAddLeadProgress(QList<CDraw*>& retData)
{
    uint64_t retProg = 0;
    retProg = addLeadProgress();
    if (retProg > 100)
    {
        convertData(retProg, retData, g_pTechs);

        if (g_pTechs) delete[] g_pTechs;
        if (g_pleadSetting) delete[] g_pleadSetting;
    }
    return retProg;
}

void CurveOptm::IAddMicroSetting(void* pSetting)
{
    addMicroSetting((uint64_t)pSetting);
}

void CurveOptm::IAddMicro(const QList<CDraw*>& tSelList)
{
    LOG_INFO("IAddMicro called with " << tSelList.size() << " objects");
    
    g_pTechs = new FiberLaserTech[tSelList.size()];
    if (!g_pTechs) {
        LOG_ERROR("Failed to allocate FiberLaserTech array");
        return;
    }
    
    g_pleadSetting = new LeadSetting[tSelList.size()];
    if (!g_pleadSetting) {
        LOG_ERROR("Failed to allocate LeadSetting array");
        delete[] g_pTechs;
        return;
    }
    //FiberLaserTech* pTechs = new FiberLaserTech[tSelList.size()];
    //LeadSetting* pleadSetting = new LeadSetting[tSelList.size()];

    uint8_t bitValue[16]{ 0 };
    unsigned short ref = 0;
    for (int i = 0; i < tSelList.size(); ++i)
    {
        if (!tSelList[i]) {
            LOG_WARNING("Null tSelList[" << i << "]");
            continue;
        }
        
        auto tech = tSelList[i]->getFiberLaserTech();
        g_pTechs[i] = tech;

        memset(bitValue, 0, sizeof(bitValue));
        ref = 1;
        for (size_t j = 0; j < sizeof(bitValue); ++j)
        {
            bitValue[j] = (ref & tech.m_sBitLeadLineFunc) == ref;
            ref <<= 1;
        }
        if (bitValue[15] == 0)
        {
            bitValue[14] = 0;
            bitValue[13] = 0;
            bitValue[11] = 0;
            bitValue[10] = 0;
        }
        g_pleadSetting[i].leadInType = 0;
        if (bitValue[13] == 1)
        {
            setBitValue(g_pleadSetting[i].leadInType, 0, 1);
        }
        if (bitValue[14] == 1)
        {
            setBitValue(g_pleadSetting[i].leadInType, 1, 1);
        }
        g_pleadSetting[i].leadOutType = 0;
        if (bitValue[10] == 1)
        {
            setBitValue(g_pleadSetting[i].leadOutType, 0, 1);
        }
        if (bitValue[11] == 1)
        {
            setBitValue(g_pleadSetting[i].leadOutType, 1, 1);
        }
        g_pleadSetting[i].leadOutOffLight = bitValue[9];

        g_pleadSetting[i].leadInLineLength = tech.m_fImportLeadLen;
        g_pleadSetting[i].leadInLineAngle = tech.m_fImportLeadAngle;
        g_pleadSetting[i].leadInArcRadius = tech.m_fImportLeadRadius;
        g_pleadSetting[i].leadInCircle = 0.0;
        if (bitValue[12]) g_pleadSetting[i].leadInCircle = tech.m_fImportHoleRadius;

        g_pleadSetting[i].leadOutLineLength = tech.m_fExportLeadLen;
        g_pleadSetting[i].leadOutLineAngle = tech.m_fExportLeadAngle;
        g_pleadSetting[i].leadOutArcRadius = tech.m_fExportLeadRadius;
        if (bitValue[8])
        {
            if (bitValue[7] == 0) g_pleadSetting[i].leadInPos = 101;
            else g_pleadSetting[i].leadInPos = 102;
        }

        if (bitValue[6])
        {
            g_pleadSetting[i].leadInPos = tech.m_fLeadPosRate * 100;
        }
        if (bitValue[5])
        {
            g_pleadSetting[i].leadInPos = 103;
        }
        g_pleadSetting[i].activatedOnClosedCurve = bitValue[4];
        g_pleadSetting[i].checkCross = bitValue[2];
        g_pleadSetting[i].adjustLength = 1;
        if (bitValue[1]) g_pleadSetting[i].activatedType = 2;
        if (bitValue[3]) g_pleadSetting[i].activatedType = 1;
        if (bitValue[1] && bitValue[3]) g_pleadSetting[i].activatedType = 0;
    }

    if (g_pleadSetting[0].leadInType == 0)
    {
        for (int i = 0; i < tSelList.size(); ++i)
        {
            g_pleadSetting[i].leadInType = 1;
            g_pleadSetting[i].leadInLineLength = 10;
            g_pleadSetting[i].leadInLineAngle = 60;
        }
    }
    //判断内外膜
    if (/*leadMode == 1 && */bitValue[0] == 1)
    {
        //            ContourHierarchy contourHierarchy;
        //            contourHierarchy.sort(tSelList);
        g_pleadSetting[0].adjustPos = 1;
    }

    //添加引线参数
    addLeadSetting((uint64_t)g_pleadSetting);

    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        if (g_pTechs) delete[] g_pTechs;
        if (g_pleadSetting) delete[] g_pleadSetting;
        return;
    }
    
    convertData(tSelList, pFileData);
    addMicro((uint64_t)pFileData);
    delete pFileData;
    
    LOG_INFO("IAddMicro completed");
}

uint64_t CurveOptm::IAddMicroProgress(QList<CDraw*>& retData)
{
    uint64_t retProg = 0;
    retProg = addMicroProgress();
    if (retProg > 100)
    {
        convertData(retProg, retData, g_pTechs);

        if (g_pTechs) delete[] g_pTechs;
        if (g_pleadSetting) delete[] g_pleadSetting;
    }
    return retProg;
}

void CurveOptm::ISimplyfyNodes(const QList<CDraw*>& tSelList)
{
    LOG_INFO("ISimplyfyNodes called with " << tSelList.size() << " objects");
    
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return;
    }
    
    convertData(tSelList, pFileData);
    simplyfyNode((uint64_t)pFileData);
    delete pFileData;
}

uint64_t CurveOptm::ISimplyfyNodesProgress(QList<CDraw*>& retData)
{
    uint64_t retProg = 0;
    retProg = simplyfyNodeProgress();
    if (retProg > 100)
    {
        convertData(retProg, retData);
    }
    return retProg;
}

void CurveOptm::ISimplifyCurve(Curve *pCurve)
{
    if (!pCurve) {
        LOG_ERROR("Curve pointer is null");
        return;
    }
    
    LOG_INFO("ISimplifyCurve called");
    
    QList<CDraw*> tSelList;
    QList<CDraw*> retData;
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return;
    }
    
    tSelList.append(pCurve);
    convertData(tSelList, pFileData);
    simplyfyNode((uint64_t)pFileData);

    uint64_t retProg = 0;
    int iterations = 0;
    while (true) {
        QThread::msleep(20);
        retProg = simplyfyNodeProgress();
        if (retProg > 100)
        {
            LOG_INFO("ISimplifyCurve completed after " << iterations << " iterations");
            convertData(retProg, retData);
            break;
        }
        iterations++;
    }
    
    pCurve->RemoveAllEleList();
    if (!retData.empty())
    {
        pCurve->SetEleList(((Curve*)(retData.first()))->GetEleList());
        LOG_INFO("ISimplifyCurve applied result");
    }
    else
    {
        LOG_WARNING("ISimplifyCurve no result data");
    }
}

void CurveOptm::ISelectSimilar(uint64_t id, const QList<CDraw *> &tSelList)
{
    LOG_INFO("ISelectSimilar called with id: " << id << ", objects: " << tSelList.size());
    
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return;
    }
    
    convertData(tSelList, pFileData);
    selectSimilar(id, (uint64_t)pFileData);
    delete pFileData;
}

uint64_t CurveOptm::ISelectSimilarProgress(QList<uint64_t> &retIds)
{
    LOG_INFO("ISelectSimilarProgress called");
    
    uint64_t retProg = 0;
    retProg = selectSimilarProgress();
    if (retProg > 100)
    {
        std::vector<uint64_t>* ids = (std::vector<uint64_t>*)retProg;
        if (ids) {
            LOG_INFO("Found " << ids->size() << " similar objects");
            for (const auto& id : *ids)
            {
                retIds.push_back(id);
            }
        }
        else {
            LOG_WARNING("ISelectSimilarProgress returned null ids");
        }
    }
    return retProg;
}

void CurveOptm::UnionPolygons(const QList<CDraw *> &tSelList, QList<CDraw*>& retData)
{
    LOG_INFO("UnionPolygons called with " << tSelList.size() << " objects");
    
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return;
    }
    
    convertData(tSelList, pFileData);
    uint64_t retProg = IUnionPolygons((uint64_t)pFileData);
    delete pFileData;
    convertData(retProg, retData);
    
    LOG_INFO("UnionPolygons completed");
}

void CurveOptm::Straighten(const QList<CDraw *> &tSelList, double angle)
{
    LOG_INFO("Straighten called with " << tSelList.size() << " objects, angle: " << angle);
    
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return;
    }
    
    convertData(tSelList, pFileData);
    IStraighten((uint64_t)pFileData, angle);
    delete pFileData;
}

uint64_t CurveOptm::IStraightenProgress(QList<CDraw*>& retData)
{
    LOG_INFO("IStraightenProgress called");
    
    uint64_t retProg = 0;
    retProg = straightenProgress();
    if (retProg > 100)
    {
        convertData(retProg, retData);
    }
    return retProg;
}

void CurveOptm::Trimming(const QList<CDraw *> &tSelList)
{
    FileData* pFileData = new FileData();
    convertData(tSelList, pFileData);
    ITrimming((uint64_t)pFileData);
    delete pFileData;
}

uint64_t CurveOptm::ITrimmingProgress(QList<CDraw*>& retData)
{
    uint64_t retProg = 0;
    retProg = trimmingProgress();
    if (retProg > 100)
    {
        convertData(retProg, retData);
    }
    return retProg;
}

void CurveOptm::sortShortestPath(QList<CDraw *> &source, uint8_t method, double tolerance)
{
    int layer = 0;
    sortLoop(source, layer, method, tolerance);
}

void getSortEntPoints(const QList<CDraw *>& source, std::deque<PartInfo>& points)
{
    PartInfo point;
    for (const auto& ent : source)
    {
        if (ent->getDrawType() == DRAWTYPE_GROUP)
        {
            if (((CGroup*)ent)->getGroupList().size() == 1)
            {
                auto& entity = ((CGroup*)ent)->getGroupList().front();
                point.startPt.x = entity->GetFirstPoint().rx() / DATA_UNIT;
                point.startPt.y = entity->GetFirstPoint().ry() / DATA_UNIT;
                point.endPt.x = entity->GetLastPoint().rx() / DATA_UNIT;
                point.endPt.y = entity->GetLastPoint().ry() / DATA_UNIT;
                if (entity->IsClosed())
                {
                    point.isClosed = true;
                }
                else
                {
                    point.isClosed = false;
                }
            }
            else
            {
                point.startPt.x = (ent->m_DrawRect.MinPoint().rx() + ent->m_DrawRect.Width() * 0.5) / DATA_UNIT;
                point.startPt.y = (ent->m_DrawRect.MaxPoint().ry() + ent->m_DrawRect.Height() * 0.5) / DATA_UNIT;
                point.endPt.x = point.startPt.x;
                point.endPt.y = point.startPt.y;
                point.isClosed = true;
            }
        }
        else if (ent->getDrawType() == DRAWTYPE_PIECE)
        {
            if (((CPiece*)ent)->m_CurveList.size() == 1)
            {
                auto& entity = ((CPiece*)ent)->m_CurveList.front();
                point.startPt.x = entity->GetFirstPoint().rx() / DATA_UNIT;
                point.startPt.y = entity->GetFirstPoint().ry() / DATA_UNIT;
                point.endPt.x = entity->GetLastPoint().rx() / DATA_UNIT;
                point.endPt.y = entity->GetLastPoint().ry() / DATA_UNIT;
                if (entity->IsClosed())
                {
                    point.isClosed = true;
                }
                else
                {
                    point.isClosed = false;
                }
            }
            else
            {
                point.startPt.x = (ent->m_DrawRect.MinPoint().rx() + ent->m_DrawRect.Width() * 0.5) / DATA_UNIT;
                point.startPt.y = (ent->m_DrawRect.MaxPoint().ry() + ent->m_DrawRect.Height() * 0.5) / DATA_UNIT;
                point.endPt.x = point.startPt.x;
                point.endPt.y = point.startPt.y;
                point.isClosed = true;
            }
        }
        else
        {
            point.startPt.x = ent->GetFirstPoint().rx() / DATA_UNIT;
            point.startPt.y = ent->GetFirstPoint().ry() / DATA_UNIT;
            point.endPt.x = ent->GetLastPoint().rx() / DATA_UNIT;
            point.endPt.y = ent->GetLastPoint().ry() / DATA_UNIT;
            if (ent->IsClosed())
            {
                point.isClosed = true;
            }
            else
            {
                point.isClosed = false;
            }
        }
        points.push_back(point);
    }
}
void CurveOptm::sortLoop(QList<CDraw *> &source, int& layer, uint8_t method, double tolerance)
{
    layer += 1;
    QList<CDraw *> deepest;
    QList<CDraw *> mid;
    for (const auto& ent : source)
    {
        if (ent->getDrawType() == DRAWTYPE_GROUP)
        {
            auto groupList = ((CGroup*)ent)->getGroupList();
            sortLoop(groupList, layer, method, tolerance);
            mid.push_back(ent);
        }
        else if (ent->getDrawType() == DRAWTYPE_PIECE)
        {
            sortLoop(((CPiece*)ent)->m_CurveList, layer, method, tolerance);
            mid.push_back(ent);
        }
        else
        {
            deepest.push_back(ent);
            mid.push_back(ent);
        }
    }
    if (mid.size() == deepest.size() && layer != 1)
    {
        FileData* pFileData = new FileData();
        convertData(deepest, pFileData);
        auto sorted = sortFromInsideToOutside((uint64_t)pFileData);
        delete pFileData;
        auto sortedVectorPtr = (std::deque<SortResult>*)sorted;
        QList<CDraw *> sortedEnts;
        for (const auto& entId : *sortedVectorPtr)
        {
            sortedEnts.push_back(*(source.begin() + entId.id));
            if (entId.reversed == true)
            {
                auto drawType = sortedEnts.back()->getDrawType();
                if (drawType != DRAWTYPE_GROUP && drawType != DRAWTYPE_PIECE)
                {
                    Curve* pCurve = dynamic_cast<Curve*>(sortedEnts.back());
                    GeoUtility::reverseCurve(pCurve);
                }
            }
        }
        source = sortedEnts;
    }
    else
    {
        std::deque<PartInfo>* pointsPtr = new std::deque<PartInfo>();
        getSortEntPoints(mid, *pointsPtr);
        auto sorted = sortByShortestPath((uint64_t)pointsPtr, method, tolerance);
        delete pointsPtr;
        auto sortedVectorPtr = (std::deque<SortResult>*)sorted;
        QList<CDraw *> sortedEnts;
        for (const auto& entId : *sortedVectorPtr)
        {
            sortedEnts.push_back(*(source.begin() + entId.id));
            if (entId.reversed == true)
            {
                auto drawType = sortedEnts.back()->getDrawType();
                if (drawType != DRAWTYPE_GROUP && drawType != DRAWTYPE_PIECE)
                {
                    Curve* pCurve = dynamic_cast<Curve*>(sortedEnts.back());
                    GeoUtility::reverseCurve(pCurve);
                }
            }
        }
        source = sortedEnts;
    }
}

void CurveOptm::IAddFuncPtr(uint64_t ptr)
{
    addFuncPtr(ptr);
}

void CurveOptm::ISendCmd(uint64_t ptr)
{
    sendCmd(ptr);
}

void CurveOptm::ICreateData(const QList<CDraw*>& tSelList, bool isCut)
{
    LOG_INFO("ICreateData called with " << tSelList.size() << " objects, isCut: " << isCut);
    
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return;
    }
    
    convertData(tSelList, pFileData);
    createData((uint64_t)pFileData, isCut);
    delete pFileData;
    
    LOG_INFO("ICreateData completed");
}

uint64_t CurveOptm::ICreateDataProgress()
{
    return createDataProgress();
}

void CurveOptm::IRmvTinySetting(double dMicroCurveLength)
{
    removeTinySetting(dMicroCurveLength);
}

void CurveOptm::IRmvTiny(const QList<CDraw*>& tSelList)
{
    LOG_INFO("IRmvTiny called with " << tSelList.size() << " objects");
    
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return;
    }
    
    convertData(tSelList, pFileData);
    rmvTiny((uint64_t)pFileData);
    delete pFileData;
}

uint64_t CurveOptm::IRmvTinyProgress(QList<CDraw*>& retData)
{
    LOG_INFO("IRmvTinyProgress called");
    
    uint64_t retProg = 0;
    retProg = rmvTinyProgress();
    if (retProg > 100)
    {
        LOG_INFO("IRmvTiny operation completed");
        convertData(retProg, retData);
    }
    return retProg;
}

void CurveOptm::IMergeCurveSetting(double dCombineMaxDist)
{
    mergeCurveSetting(dCombineMaxDist);
}

void CurveOptm::IMergeCurve(const QList<CDraw*>& tSelList)
{
    LOG_INFO("IMergeCurve called with " << tSelList.size() << " objects");
    
    FileData* pFileData = new FileData();
    if (!pFileData) {
        LOG_ERROR("Failed to allocate FileData");
        return;
    }
    
    convertData(tSelList, pFileData);
    mergeCurve((uint64_t)pFileData);
    delete pFileData;
}

uint64_t CurveOptm::IMergeCurveProgress(QList<CDraw*>& retData)
{
    LOG_INFO("IMergeCurveProgress called");
    
    uint64_t retProg = 0;
    retProg = mergeCurveProgress();
    if (retProg > 100)
    {
        LOG_INFO("IMergeCurve operation completed");
        convertData(retProg, retData);
    }
    return retProg;
}
