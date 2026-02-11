#ifndef LAYERINFO_H
#define LAYERINFO_H

#include <QObject>
#include "CDraw.h"

#define TECHTYPE_CUT   0
#define TECHTYPE_ENG   1
#define TECHTYPE_LINE_1  2

#define TECHNAME_0  "LaserCut"
#define TECHNAME_1  "Engraving"

#define TECHNAME_2  "Point"
#define TECHNAME_3  "Line"
#define TECHNAME_4  "Line_1"

class BASESTRUCT_EXPORT LayerNode
{
public:
    LayerNode();
    ~LayerNode();
    //把数据写入数据流
    void WriteDataFile(QDataStream& yztCmd);
    //从数据流获取cad数据
    void ReadDataFile(QDataStream& yztCmd);

    void release_node();

    int m_nLayer = 6;
    QString m_clrLayer = "#1f90ff";
    int m_nTechNameType = 0;//0.切割 1.雕刻
    bool m_bSelect = false;
    int m_nVisible = 1;
    QList<CDraw*> m_ScanList;
};

class BASESTRUCT_EXPORT LayerInfo : public QObject
{
    Q_OBJECT
public:
    LayerInfo(QObject* parent = nullptr);
    ~LayerInfo();

    //把数据写入数据流
    void WriteDataFile(QDataStream& yztCmd);
    //从数据流获取cad数据
    void ReadDataFile(QDataStream& yztCmd);

    void refreshList(int* nLayerArr, int nNum);
    void release_info();
public:
    QList<LayerNode*> m_LayerList; //有数据的图层列表

signals:
};

#endif // LAYERINFO_H
