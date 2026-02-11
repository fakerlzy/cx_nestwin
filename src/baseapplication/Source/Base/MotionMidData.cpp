#include "MotionMidData.h"
#include <math.h>
#include <QDir>
#include <qmath.h>
#include <QTextCodec>
#include "./Global.h"
#include "CircleList.cpp"
bool m_bEnableCoorValue[CRD_NUM][AXIS_NUM] = { {false} };
QString m_strCoorTitle[AXIS_NUM] = {"X","Y","Z","A","U","V","W","B"};


LayerPara::LayerPara()
{

}

LayerPara::~LayerPara()
{
    _hashParaName.clear();
}

void LayerPara::read_layer_value(QString strPath, QString strPackName, QString strMaterialName, QString strTechIndex, QString strfile)
{
    _strPath = strPath;
    _strPackName = strPackName;
    _strMaterialName = strMaterialName;
    _strTechIndex = strTechIndex;
    QString strLayerIndex = strfile.left(strfile.length()-4);
    _strLayerIndex = strLayerIndex;
    QString strDestPath = strPath+strPackName+"\\"+strMaterialName+"\\"+strTechIndex+"\\"+strfile;
    QSettings tSet(strDestPath, QSettings::IniFormat);
    tSet.setIniCodec(QTextCodec::codecForName("UTF-8"));
    QStringList keys = tSet.allKeys();
    foreach(QString key,keys){
        QVariant var = tSet.value(key);
        _hashParaName.insert(key,var);
    }

}

/** 所有图层共用一组参数，参数文件为 工艺名称 +".ini"
 * @brief LayerPara::read_layer_tech_value
 * @param strPath
 * @param strPackName
 * @param strMaterialName
 * @param strTechIndex
 */
void LayerPara::read_layer_tech_value(QString strPath, QString strPackName, QString strMaterialName, QString strTechIndex)
{
    _strPath = strPath;
    _strPackName = strPackName;
    _strMaterialName = strMaterialName;
    _strTechIndex = strTechIndex;
    QString strLayerIndex = strTechIndex;
    _strLayerIndex = strLayerIndex;
    QString strDestPath = strPath+strPackName+"\\"+strMaterialName+"\\"+strTechIndex+".ini";
    QSettings tSet(strDestPath, QSettings::IniFormat);
    tSet.setIniCodec(QTextCodec::codecForName("UTF-8"));
    QStringList keys = tSet.allKeys();
    foreach(QString key,keys){
        QVariant var = tSet.value(key);
        _hashParaName.insert(key,var);
    }

}

QVariant LayerPara::get_para_value(QString strParaName)
{
    return _hashParaName.value(strParaName);
}

QVariant LayerPara::try_get_para_value(QString strParaName, QString strDefault)
{
    QVariant tVar = _hashParaName.value(strParaName);
    if (tVar == QVariant()||tVar == "Infinity") {
        _hashParaName.insert(strParaName,strDefault);
        tVar = strDefault;
        QString strDestPath = _strPath+_strPackName+"\\"+_strMaterialName+"\\"+_strTechIndex+"\\"+_strLayerIndex+".ini";
        QSettings tSet(strDestPath, QSettings::IniFormat);
        tSet.setIniCodec(QTextCodec::codecForName("UTF-8"));
        tSet.setValue(strParaName,strDefault);
        tSet.sync();
    }
    return  tVar;

}


TechPara::TechPara()
{
    _strTechIndex = "";
    _strLayerIndex = "";
}

TechPara::~TechPara()
{
    QHash<QString,LayerPara*>::iterator i;
    for(i=_hashLayerName.begin();i!=_hashLayerName.end();++i){
        LayerPara * pPara = i.value();
        delete pPara;
    }
    _hashLayerName.clear();
}

void TechPara::read_tech_value(QString strPath, QString strPackName, QString strMaterialName, QString strTechIndex, int nUseLayerSelfParam)
{
    _strPath = strPath;
    _strPackName = strPackName;
    _strMaterialName = strMaterialName;
    _strTechIndex = strTechIndex;
    //读取该材质下所有的工艺文件夹
    QString strDestPath = strPath+strPackName+"\\"+strMaterialName+"\\"+strTechIndex;
    //根据参数库目录下文件夹数量判断工艺种类，工艺文件夹按照序号存放，文件夹名称就是从0数起的数字
    QVariantList list;
    QString filter = "*";
    QDir searchDir = QDir(strDestPath);
    QStringList files = searchDir.entryList(QDir::Files | QDir::Readable, QDir::Name);

    foreach(QString str, files) {
        if (filter == "*" || str.endsWith(filter)) {
            list.append(str);
        }
    }
    foreach(auto var,list){
        QString strfile = var.toString();
        if(strfile.indexOf(".ini")==-1){
            continue;
        }

        //所有颜色遍历一遍，根据是否勾选图层参数独立判断参数来源，如果图层参数独立不勾选，所有参数来自同一个ini，但分N条记录存放一样的参数内容
        LayerPara * pLayerPara = _creat_layer_value(strPath,strPackName,strMaterialName,strTechIndex,strfile,nUseLayerSelfParam);
        _hashLayerName.insert(strfile,pLayerPara);
    }

}

LayerPara *TechPara::get_layer(QString strLayerIndex)
{
    _strLayerIndex = strLayerIndex;
    LayerPara * pLayer = _hashLayerName.value(_strLayerIndex+".ini");
    return pLayer;
}

LayerPara *TechPara::_creat_layer_value(QString strPath, QString strPackName, QString strMaterialName, QString strTechIndex, QString strfile, int nUseLayerSelfParam)
{
    LayerPara * pPara = new LayerPara();
    if(nUseLayerSelfParam==1){

        pPara->read_layer_value(strPath,strPackName,strMaterialName,strTechIndex,strfile);
    }
    else if(nUseLayerSelfParam==0){
        pPara->read_layer_tech_value(strPath,strPackName,strMaterialName,strTechIndex);
    }
    return pPara;
}

MaterialPara::MaterialPara()
{

}

MaterialPara::~MaterialPara()
{
    QHash<QString,TechPara*>::iterator i;
    for(i=_hashTechName.begin();i!=_hashTechName.end();++i){
        TechPara * pPara = i.value();
        delete pPara;
    }
    _hashTechName.clear();
}

void MaterialPara::set_material_name(QString strMaterialName)
{
    _strMaterialName = strMaterialName;
}

void MaterialPara::set_tech_index(QString strTechIndex)
{
    _strTechIndex = strTechIndex;
}


void MaterialPara::read_material_value(QString strPath, QString strPackName, QString strMaterialName, int nUseLayerSelfParam)
{
    _strMaterialName = strMaterialName;
    _strPath = strPath;
    _strPackName = strPackName;
    //读取该材质下所有的工艺文件夹
//    QString strDestPath = strPath+strPackName+"\\"+strMaterialName;
    QString strDestPath = strPath+strPackName+"/"+strMaterialName;
    //根据参数库目录下文件夹数量判断工艺种类，工艺文件夹按照序号存放，文件夹名称就是从0数起的数字
    QVariantList list;

    QDir searchDir = QDir(strDestPath);
    searchDir.setFilter(QDir::AllDirs | QDir::NoDotAndDotDot);
    searchDir.setSorting(QDir::Name);
    QFileInfoList infolist = searchDir.entryInfoList();
    QFileInfoList::const_iterator cit = infolist.begin();
    while (cit != infolist.end()) {
        list.append((*cit++).fileName());
    }
    //材质目录下所有工艺编号文件夹
    foreach(auto var,list){
        QString strTechIndex = var.toString();
        TechPara * pTechPara = _creat_tech_value(strPath,strPackName,strMaterialName,strTechIndex,nUseLayerSelfParam);
        _hashTechName.insert(strTechIndex,pTechPara);
    }

}

TechPara *MaterialPara::get_tech(QString strTechIndex)
{
    _strTechIndex = strTechIndex;
    TechPara * pTech = _hashTechName.value(_strTechIndex);
    return  pTech;
}

TechPara *MaterialPara::_creat_tech_value(QString strPath, QString strPackName, QString strMaterialName, QString strTechIndex, int nUseLayerSelfParam)
{
    TechPara * pPara = new TechPara();
    pPara->read_tech_value(strPath,strPackName,strMaterialName,strTechIndex,nUseLayerSelfParam);
    return pPara;
}

PackPara::PackPara()
{

}

PackPara::~PackPara()
{
    clear_data();
}

void PackPara::clear_data()
{
    QHash<QString,MaterialPara*>::iterator i;
    for(i=_hashPackName.begin();i!=_hashPackName.end();++i){
        MaterialPara * pPara = i.value();
        delete pPara;
    }
    _hashPackName.clear();
}

/** 从ini文件读数据存放到内存
 * @brief PackPara::read_pack_value
 * @param strPath
 * @param strPackName
 */
void PackPara::read_pack_value(QString strPath, QString strPackName, int nUseLayerSelfParam)
{
    _strPackName = strPackName;
    clear_data();
    //根据参数库目录下文件夹数量判断材质种类
    QVariantList list;

    QDir searchDir = QDir(strPath+strPackName);
    searchDir.setFilter(QDir::AllDirs | QDir::NoDotAndDotDot);
    searchDir.setSorting(QDir::Name);
    QFileInfoList infolist = searchDir.entryInfoList();
    QFileInfoList::const_iterator cit = infolist.begin();
    while (cit != infolist.end()) {
        list.append((*cit++).fileName());
    }
    foreach(auto var,list){
        QString strMaterialName = var.toString();
        MaterialPara * pMaterial = _creat_material_value(strPath,strPackName,strMaterialName,nUseLayerSelfParam);
        _hashPackName.insert(strMaterialName,pMaterial);
    }
}

void PackPara::set_root_path(QString strPath)
{
    _strPath = strPath;
}
void PackPara::set_pack_name(QString strPackName)
{
    _strPackName = strPackName;
}
void PackPara::set_material_name(QString strMaterialName)
{
    _strMaterialName = strMaterialName;
}
void PackPara::set_tech_index(QString strTechIndex)
{
    _strTechIndex = strTechIndex;
}

int PackPara::get_tech_index()
{
    return _strTechIndex.toInt();
}
void PackPara::set_layer_index(QString strLayerIndex)
{
    _strLayerIndex = strLayerIndex;
}

QVariant PackPara::get_para_value(QString strParaName)
{
    MaterialPara * pMaterial = _hashPackName.value(_strMaterialName);
    TechPara * pTech = pMaterial->get_tech(_strTechIndex);
    LayerPara * pLayer = pTech->get_layer(_strLayerIndex);
    QVariant var;
    var = pLayer->get_para_value(strParaName);
    return var;
}

QVariant PackPara::try_get_para_value(QString strParaName, QString strDefault)
{
    MaterialPara * pMaterial = _hashPackName.value(_strMaterialName);
    TechPara * pTech = pMaterial->get_tech(_strTechIndex);
    LayerPara * pLayer = pTech->get_layer(_strLayerIndex);
    QVariant var;
    var = pLayer->try_get_para_value(strParaName,strDefault);
    return var;

}

MaterialPara * PackPara::_creat_material_value(QString strPath, QString strPackName, QString strMaterialName, int nUseLayerSelfParam)
{
    MaterialPara * pMaterial = new MaterialPara();

    pMaterial->read_material_value(strPath,strPackName,strMaterialName,nUseLayerSelfParam);

    return pMaterial;
}


//G代码行基类********************************
double MotionBaseNode::_dWorkAcc = 10;
int MotionBaseNode::_nArcLmtSpeed = 0; //=1圆弧限速 =0不限速
MotionBaseNode::MotionBaseNode()
{
    _cNodeType = NODE_NULL;//节点类型
    _nLineIndex = 0;//行号

}

MotionBaseNode::~MotionBaseNode()
{

}

void MotionBaseNode::WriteDataFile(QDataStream& dFile)
{
    dFile << _cNodeType;
    dFile << _nLineIndex;
}

void MotionBaseNode::ReadDataFile(QDataStream& dFile)
{
    dFile >> _cNodeType;
    dFile >> _nLineIndex;
}

unsigned char MotionBaseNode::get_node_type()
{
    return _cNodeType;
}

void MotionBaseNode::set_node_type(unsigned char cNodeType)
{
    _cNodeType = cNodeType;
}

int MotionBaseNode::get_line_index()
{
    return _nLineIndex;
}

void MotionBaseNode::set_line_index(int nLineIndex)
{
    _nLineIndex = nLineIndex;
}

void MotionBaseNode::set_work_acc(double dWorkAcc, int nArcLmtSpeed)
{
    _dWorkAcc = dWorkAcc;
    _nArcLmtSpeed = nArcLmtSpeed;
}

double MotionBaseNode::get_work_acc()
{
    return _dWorkAcc;
}

int MotionBaseNode::get_arc_lmt_speed()
{
    return _nArcLmtSpeed;
}


//标记图层起始和结尾的G代码的数据******************************
MotionLayerNode::MotionLayerNode()
{
    set_node_type(NODE_LAYER);
    _nLayerIndex = 0;//图层号
    _cLayerType = 0;//0.表示图层开始  1.表示图层结束
    _cEnableFill = 0;//0.不填充 1.使能填充
    _cEnableFram = 0;//0.填充状态下不加工外轮廓 1.填充状态下使能加工外轮廓
}

MotionLayerNode::~MotionLayerNode()
{
}

void MotionLayerNode::WriteDataFile(QDataStream& dFile)
{
    MotionBaseNode::WriteDataFile(dFile);
    dFile << _nLayerIndex;
    dFile << _cLayerType;
    dFile << _rcLayerRect;
}

void MotionLayerNode::ReadDataFile(QDataStream& dFile)
{
    MotionBaseNode::ReadDataFile(dFile);
    dFile >> _nLayerIndex;
    dFile >> _cLayerType;
    dFile >> _rcLayerRect;
}

int MotionLayerNode::get_layer_index()
{
    return _nLayerIndex;
}

void MotionLayerNode::set_layer_index(int nLayerIndex)
{
    _nLayerIndex = nLayerIndex;
}

unsigned char MotionLayerNode::get_layer_type()
{
    return _cLayerType;
}

void MotionLayerNode::set_layer_type(unsigned char cLayerType)
{
    _cLayerType = cLayerType;
}

unsigned char MotionLayerNode::get_enable_fram()
{
    return _cEnableFram;
}

void MotionLayerNode::set_enable_fram(unsigned char cEnableFram)
{
    _cEnableFram = cEnableFram;
}

unsigned char MotionLayerNode::get_enable_fill()
{
    return _cEnableFill;
}

void MotionLayerNode::set_enable_fill(unsigned char cEnableFill)
{
    _cEnableFill = cEnableFill;
}

void MotionLayerNode::set_layer_rect(QRectF trc)
{
    _rcLayerRect = trc;
}

QRectF MotionLayerNode::get_layer_rect()
{
    return _rcLayerRect;
}

void MotionLayerNode::creat_gcode_file(QTextStream& fileOut, int nCrdIndex)
{
    QString strLayerIndex = QString("%1").arg(get_layer_index());
    QString strLineIndex = QString("N%1").arg(get_line_index());
    QRectF rect = get_layer_rect();
    QString strRect = QString("rect top_left_width_height %1 %2 %3 %4\n").arg(rect.left()).arg(rect.top()).arg(rect.width()).arg(rect.height());
    QString strTemp = "";
    if (get_layer_type() == 0) {
        //图层起始位置
        strTemp = strLineIndex + " layer start " + strLayerIndex + "\n";
        fileOut << strTemp;
        fileOut << strRect;

    }
    else {

        fileOut << strRect;
        strTemp = strLineIndex + " layer end " + strLayerIndex + "\n";
        fileOut << strTemp;
    }

}

//标记零件起始和结尾的的G代码的数据******************************
MotionPieceNode::MotionPieceNode()
{
    set_node_type(NODE_PIECE);
    _nPieceIndex = 0;//零件号
    _cPieceType = 0;//0.表示零件数据开始  1.表示零件数据结束
    _cEnableFram = 1;//0.外轮廓不加工 1.使能加工外轮廓
    _ptPieceStart = QPoint();//零件起点坐标
    _ptPieceEnd = QPoint();//零件终点坐标

}

MotionPieceNode::~MotionPieceNode()
{
}

void MotionPieceNode::WriteDataFile(QDataStream& dFile)
{
    MotionBaseNode::WriteDataFile(dFile);
    dFile << _nPieceIndex;
    dFile << _cPieceType;
    dFile << _rcPieceRect;
}

void MotionPieceNode::ReadDataFile(QDataStream& dFile)
{
    MotionBaseNode::ReadDataFile(dFile);
    dFile >> _nPieceIndex;
    dFile >> _cPieceType;
    dFile >> _rcPieceRect;
}

int MotionPieceNode::get_piece_index()
{
    return _nPieceIndex;
}

void MotionPieceNode::set_piece_index(int nPieceIndex)
{
    _nPieceIndex = nPieceIndex;
}

unsigned char MotionPieceNode::get_piece_type()
{
    return _cPieceType;
}

void MotionPieceNode::set_piece_type(unsigned char cPieceType)
{
    _cPieceType = cPieceType;
}

unsigned char MotionPieceNode::get_enable_fram()
{
    return _cEnableFram;
}

void MotionPieceNode::set_enable_fram(unsigned char cEnableFram)
{
    _cEnableFram = cEnableFram;
}

void MotionPieceNode::set_piece_rect(QRectF trc)
{
    _rcPieceRect = trc;
}

QRectF MotionPieceNode::get_piece_rect()
{
    return _rcPieceRect;
}

void MotionPieceNode::creat_gcode_file(QTextStream &fileOut, int nCrdIndex)
{

    QString strPieceIndex = QString("%1").arg(get_piece_index());
    QString strLineIndex =  QString("N%1").arg(get_line_index());
    QRectF rect = get_piece_rect();
    QString strRect = QString("rect top_left_width_height %1 %2 %3 %4\n").arg(rect.left()).arg(rect.top()).arg(rect.width()).arg(rect.height());
    QString strTemp = "";
    if(get_piece_type()==0){
        //图层起始位置
        strTemp = strLineIndex +" piece start "+ strPieceIndex + "\n";
        fileOut << strTemp;
        fileOut << strRect;

    }
    else{

        fileOut << strRect;
        strTemp = strLineIndex +" piece end "+ strPieceIndex + "\n";
        fileOut << strTemp;
    }

}

//标记曲线起始和结尾的的G代码的数据******************************
MotionCurveNode::MotionCurveNode()
{
    set_node_type(NODE_CURVE);
    _nCurveIndex = 0;//曲线序号
    _cCurveType = 0;//0.表示曲线开始  1.表示曲线结束
}

MotionCurveNode::~MotionCurveNode()
{
}

void MotionCurveNode::WriteDataFile(QDataStream& dFile)
{
    MotionBaseNode::WriteDataFile(dFile);
    dFile << _nCurveIndex;
    dFile << _cCurveType;
    dFile << _rcCurveRect;
}

void MotionCurveNode::ReadDataFile(QDataStream& dFile)
{
    MotionBaseNode::ReadDataFile(dFile);
    dFile >> _nCurveIndex;
    dFile >> _cCurveType;
    dFile >> _rcCurveRect;
}

int MotionCurveNode::get_curve_index()
{
    return _nCurveIndex;
}

void MotionCurveNode::set_curve_index(int nCurveIndex)
{
    _nCurveIndex = nCurveIndex;
}

unsigned char MotionCurveNode::get_curve_type()
{
    return _cCurveType;
}

void MotionCurveNode::set_curve_type(unsigned char cCurveType)
{
    _cCurveType = cCurveType;
}

void MotionCurveNode::set_curve_rect(QRectF trc)
{
    _rcCurveRect = trc;
}

QRectF MotionCurveNode::get_curve_rect()
{
    return _rcCurveRect;
}

unsigned char MotionCurveNode::get_enable_process()
{
    return _cEnableProcess;
}

void MotionCurveNode::set_enable_process(unsigned char cEnableProcess)
{
    _cEnableProcess = cEnableProcess;
}

void MotionCurveNode::creat_gcode_file(QTextStream &fileOut, int nCrdIndex)
{
    if(_cEnableProcess==0){
        return;
    }

    QString strCurveIndex = QString("%1").arg(get_curve_index());
    QString strLineIndex =  QString("N%1").arg(get_line_index());
    QRectF rect = get_curve_rect();
    QString strRect = QString("rect top_left_width_height %1 %2 %3 %4\n").arg(rect.left()).arg(rect.top()).arg(rect.width()).arg(rect.height());
    QString strTemp = "";
    if(get_curve_type()==0){
        //图层起始位置
        strTemp = /*strLineIndex +*/"curve start "+ strCurveIndex + "\n";
        fileOut << strTemp;
        fileOut << strRect;

    }
    else{

        fileOut << strRect;
        strTemp = /*strLineIndex +*/"curve end "+ strCurveIndex + "\n";
        fileOut << strTemp;
    }
}

MotionCoorBaseNode::MotionCoorBaseNode()
{

    for (int i = 0; i < AXIS_NUM; i++) {
        _dCoorValue[i] = 0.0;//单位mm  0.X 1.Y 2.Z 3.W 4.U 5.V 6.A 7.B
    }
    _dDestSpeed = 0;//mm/s
    _cCrdNum = 0;//坐标系编号
    //_ptComparePos;//存放当前线段二维位置比较点坐标
    //_cGcodeIndex ;//存放G代码编号
    //_cScodeIndex ;//存放S代码编号
    //_cTcodeIndex ;//存放T代码编号
}

MotionCoorBaseNode::~MotionCoorBaseNode()
{
    _ptComparePos.clear();
}

void MotionCoorBaseNode::WriteDataFile(QDataStream& dFile)
{
    int nCount = 0;
    MotionBaseNode::WriteDataFile(dFile);
    for (int i = 0; i < AXIS_NUM; i++) {
        dFile << _dCoorValue[i];
    }
    dFile << _dDestSpeed;
    dFile << _cCrdNum;
    nCount = _ptComparePos.count();
    dFile << nCount;
    for (int i = 0; i < nCount; i++) {
        dFile << _ptComparePos[i];
    }
    nCount = _cGcodeList.count();
    dFile << nCount;
    for (int i = 0; i < nCount; i++) {
        dFile << _cGcodeList[i];
    }
    nCount = _cMcodeList.count();
    dFile << nCount;
    for (int i = 0; i < nCount; i++) {
        dFile << _cMcodeList[i];
    }
    nCount = _cScodeList.count();
    dFile << nCount;
    for (int i = 0; i < nCount; i++) {
        dFile << _cScodeList[i];
    }
    nCount = _cTcodeList.count();
    dFile << nCount;
    for (int i = 0; i < nCount; i++) {
        dFile << _cTcodeList[i];
    }
    nCount = _cPcodeList.count();
    dFile << nCount;
    for (int i = 0; i < nCount; i++) {
        dFile << _cPcodeList[i];
    }
}

void MotionCoorBaseNode::ReadDataFile(QDataStream& dFile)
{
    int nCount = 0;
    MotionBaseNode::ReadDataFile(dFile);
    for (int i = 0; i < AXIS_NUM; i++) {
        dFile >> _dCoorValue[i];
    }
    dFile >> _dDestSpeed;
    dFile >> _cCrdNum;
    dFile >> nCount;
    for (int i = 0; i < nCount; i++) {
        QPointF pt;
        dFile >> pt;
        _ptComparePos.append(pt);
    }
    dFile >> nCount;
    for (int i = 0; i < nCount; i++) {
        unsigned short sValue;
        dFile >> sValue;
        _cGcodeList.append(sValue);
    }
    dFile >> nCount;
    for (int i = 0; i < nCount; i++) {
        unsigned short sValue;
        dFile >> sValue;
        _cMcodeList.append(sValue);
    }
    dFile >> nCount;
    for (int i = 0; i < nCount; i++) {
        unsigned short sValue;
        dFile >> sValue;
        _cScodeList.append(sValue);
    }
    dFile >> nCount;
    for (int i = 0; i < nCount; i++) {
        unsigned short sValue;
        dFile >> sValue;
        _cTcodeList.append(sValue);
    }
    dFile >> nCount;
    for (int i = 0; i < nCount; i++) {
        unsigned short sValue;
        dFile >> sValue;
        _cPcodeList.append(sValue);
    }
}

/** 获取单轴坐标值
 * @brief get_coor_value
 * @param nIndex 轴号
 * @param dCoorValue 坐标值
 * @return 0.获取成功 1.索引超出范围 2.轴未启用
 */
int MotionCoorBaseNode::get_coor_value(int nIndex, double& dCoorValue)
{
    if (nIndex >= AXIS_NUM) {
        return 1;
    }
    if (m_bEnableCoorValue[nIndex] == false) {
        return 2;
    }
    dCoorValue = _dCoorValue[nIndex];
    return 0;
}

/** 单轴设置坐标
 * @brief set_coor_value
 * @param nIndex 轴号索引
 * @param dCoorValue 待设置进去的坐标值
 * @return 0.设置成功 1.索引超出范围 2.轴未启用
 */
int MotionCoorBaseNode::set_coor_value(int nIndex, double dCoorValue)
{
    if (nIndex >= AXIS_NUM) {
        return 1;
    }
    if (m_bEnableCoorValue[nIndex] == false) {
        return 2;
    }
    _dCoorValue[nIndex] = dCoorValue;
    return 0;
}

int MotionCoorBaseNode::set_dest_speed(double dDestSpeed)
{
    _dDestSpeed = dDestSpeed;
    return 0;
}

double MotionCoorBaseNode::get_dest_speed()
{
    return _dDestSpeed;
}

int MotionCoorBaseNode::set_crd_num(unsigned char cCrdNum)
{
    _cCrdNum = cCrdNum;
    return 0;
}

unsigned char MotionCoorBaseNode::get_crd_num()
{
    return _cCrdNum;
}

int MotionCoorBaseNode::append_compare_pos(QPointF pt)
{
    _ptComparePos.append(pt);
    return 0;
}

int MotionCoorBaseNode::clear_compare_pos()
{
    _ptComparePos.clear();
    return 0;
}

int MotionCoorBaseNode::set_compare_pt(int nIndex, QPointF pt)
{
    int nLen = _ptComparePos.count();
    if (nIndex >= nLen) {
        return 1;
    }
    _ptComparePos[nIndex].setX(pt.x());
    _ptComparePos[nIndex].setY(pt.y());
    return 0;
}

int MotionCoorBaseNode::get_compare_pt(int nIndex, QPointF& pt)
{
    int nLen = _ptComparePos.count();
    if (nIndex >= nLen) {
        return 1;
    }
    pt.setX(_ptComparePos[nIndex].x());
    pt.setY(_ptComparePos[nIndex].y());
    return 0;
}

int MotionCoorBaseNode::get_compare_list(QList<QPointF>& ptComparePos)
{
    ptComparePos.clear();
    int nLen = _ptComparePos.count();
    for (int i = 0; i < nLen; i++) {
        ptComparePos.append(_ptComparePos[i]);
    }
    return nLen;
}

int MotionCoorBaseNode::append_g_code(unsigned short sValue)
{
    _cGcodeList.append(sValue);
    return 0;
}
int MotionCoorBaseNode::clear_g_code()
{
    _cGcodeList.clear();
    return 0;
}
int MotionCoorBaseNode::set_g_code(int nIndex, unsigned short sValue)
{
    int nLen = _cGcodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    _cGcodeList[nIndex] = sValue;
    return 0;
}
int MotionCoorBaseNode::get_g_code(int nIndex, unsigned short& sValue)
{
    int nLen = _cGcodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    sValue = _cGcodeList[nIndex];
    return 0;
}
int MotionCoorBaseNode::get_g_code_list(QList<unsigned short>& cGcodeList)
{
    cGcodeList.clear();
    int nLen = _cGcodeList.count();
    for (int i = 0; i < nLen; i++) {
        cGcodeList.append(_cGcodeList[i]);
    }
    return 0;
}

int MotionCoorBaseNode::append_m_code(unsigned short sValue)
{
    _cMcodeList.append(sValue);
    return 0;
}
int MotionCoorBaseNode::clear_m_code()
{
    _cMcodeList.clear();
    return 0;
}
int MotionCoorBaseNode::set_m_code(int nIndex, unsigned short sValue)
{
    int nLen = _cMcodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    _cMcodeList[nIndex] = sValue;
    return 0;
}
int MotionCoorBaseNode::get_m_code(int nIndex, unsigned short& sValue)
{
    int nLen = _cMcodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    sValue = _cMcodeList[nIndex];
    return 0;
}
int MotionCoorBaseNode::get_m_code_list(QList<unsigned short>& cMcodeList)
{
    cMcodeList.clear();
    int nLen = _cMcodeList.count();
    for (int i = 0; i < nLen; i++) {
        cMcodeList.append(_cGcodeList[i]);
    }
    return 0;
}
int MotionCoorBaseNode::append_s_code(unsigned short sValue)
{
    _cScodeList.append(sValue);
    return 0;
}
int MotionCoorBaseNode::clear_s_code()
{
    _cScodeList.clear();
    return 0;
}
int MotionCoorBaseNode::set_s_code(int nIndex, unsigned short sValue)
{
    int nLen = _cScodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    _cScodeList[nIndex] = sValue;
    return 0;
}
int MotionCoorBaseNode::get_s_code(int nIndex, unsigned short& sValue)
{
    int nLen = _cScodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    sValue = _cScodeList[nIndex];
    return 0;
}
int MotionCoorBaseNode::get_s_code_list(QList<unsigned short>& cScodeList)
{
    cScodeList.clear();
    int nLen = _cScodeList.count();
    for (int i = 0; i < nLen; i++) {
        cScodeList.append(_cScodeList[i]);
    }
    return 0;
}
int MotionCoorBaseNode::append_t_code(unsigned short sValue)
{
    _cTcodeList.append(sValue);
    return 0;
}
int MotionCoorBaseNode::clear_t_code()
{
    _cTcodeList.clear();
    return 0;
}
int MotionCoorBaseNode::set_t_code(int nIndex, unsigned short sValue)
{
    int nLen = _cTcodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    _cTcodeList[nIndex] = sValue;
    return 0;
}
int MotionCoorBaseNode::get_t_code(int nIndex, unsigned short& sValue)
{
    int nLen = _cTcodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    sValue = _cTcodeList[nIndex];
    return 0;
}
int MotionCoorBaseNode::get_t_code_list(QList<unsigned short>& cTcodeList)
{
    cTcodeList.clear();
    int nLen = _cTcodeList.count();
    for (int i = 0; i < nLen; i++) {
        cTcodeList.append(_cTcodeList[i]);
    }
    return 0;
}

int MotionCoorBaseNode::append_p_code(unsigned short sValue)
{
    _cPcodeList.append(sValue);
    return 0;
}
int MotionCoorBaseNode::clear_p_code()
{
    _cPcodeList.clear();
    return 0;
}
int MotionCoorBaseNode::set_p_code(int nIndex, unsigned short sValue)
{
    int nLen = _cPcodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    _cPcodeList[nIndex] = sValue;
    return 0;
}
int MotionCoorBaseNode::get_p_code(int nIndex, unsigned short& sValue)
{
    int nLen = _cPcodeList.count();
    if (nIndex >= nLen) {
        return 1;
    }
    sValue = _cPcodeList[nIndex];
    return 0;
}
int MotionCoorBaseNode::get_p_code_list(QList<unsigned short>& cPcodeList)
{
    cPcodeList.clear();
    int nLen = _cPcodeList.count();
    for (int i = 0; i < nLen; i++) {
        cPcodeList.append(_cPcodeList[i]);
    }
    return 0;
}
unsigned char MotionCoorBaseNode::get_enable_process()
{
    return _cEnableProcess;
}

void MotionCoorBaseNode::set_enable_process(unsigned char cEnableProcess)
{
    _cEnableProcess = cEnableProcess;
}

unsigned char MotionCoorBaseNode::get_enable_output()
{
    return _cEnableOutput;
}

void MotionCoorBaseNode::set_enable_output(unsigned char cEnableOutput)
{
    _cEnableOutput = cEnableOutput;
}

unsigned char MotionCoorBaseNode::get_fast_move_std()
{
    return _cFastMoveStd;
}

void MotionCoorBaseNode::set_fast_move_std(unsigned char cFastMoveStd)
{
    _cFastMoveStd = cFastMoveStd;
}


MotionCoorPointNode::MotionCoorPointNode()
{
    set_node_type(NODE_ELEMENT_POINT);
}

MotionCoorPointNode::~MotionCoorPointNode()
{

}

void MotionCoorPointNode::WriteDataFile(QDataStream &dFile)
{
    MotionCoorBaseNode::WriteDataFile(dFile);
}

void MotionCoorPointNode::ReadDataFile(QDataStream &dFile)
{
    MotionCoorBaseNode::ReadDataFile(dFile);
}

void MotionCoorPointNode::creat_gcode_file(QTextStream &fileOut, int nCrdIndex)
{
    QString strM;
    QString strS;
    QString strT;
    QString strP;
    foreach(auto sValue,_cMcodeList){
        strM += QString(" M%1\n").arg(sValue);
    }
    foreach(auto sValue,_cScodeList){
        strS += QString(" S%1\n").arg(sValue);
    }
    foreach(auto sValue,_cTcodeList){
        strT += QString("T%1\n").arg(sValue);
    }
    foreach(auto sValue,_cPcodeList){
        strP += QString(" P%1\n").arg(sValue);
    }
    QString strLine = strM+strS+strT+strP;
    fileOut << strLine;

}

MotionCoorPolylineNode::MotionCoorPolylineNode(){
    set_node_type(NODE_ELEMENT_POLYLINE);

}
MotionCoorPolylineNode::~MotionCoorPolylineNode(){

}

void MotionCoorPolylineNode::WriteDataFile(QDataStream &dFile)
{
    MotionCoorBaseNode::WriteDataFile(dFile);
    dFile << _dRadius;
}

void MotionCoorPolylineNode::ReadDataFile(QDataStream &dFile)
{
    MotionCoorBaseNode::ReadDataFile(dFile);
    dFile >> _dRadius;
}

void MotionCoorPolylineNode::set_radius(double dRadius)
{
    _dRadius = dRadius;
}

double MotionCoorPolylineNode::get_radius()
{
    return _dRadius;
}

void MotionCoorPolylineNode::creat_gcode_file(QTextStream &fileOut, int nCrdIndex)
{
    if(_cEnableProcess==0){
        return;
    }
    QString strLineIndex =  QString("N%1").arg(get_line_index());
    QString strG;
    QString strM;
    QString strS;
    QString strT;
    QString strP;
    QString strF;
    QString strWork;
    QString strFastMove;
    QString strOutPut;
    QString strComparePos;

    QString strCoor;
    foreach(auto sValue,_cGcodeList){
        strG += QString(" G%1 ").arg(sValue);
    }
    for(int i=0;i<AXIS_NUM;i++){
        if(m_bEnableCoorValue[nCrdIndex][i]==true){
            strCoor += m_strCoorTitle[i];
            strCoor += QString("%1 ").arg(_dCoorValue[i]);
        }
    }
    foreach(auto sValue,_cMcodeList){
        strM += QString(" M%1").arg(sValue);
    }
    foreach(auto sValue,_cScodeList){
        strS += QString(" S%1").arg(sValue);
    }
    foreach(auto sValue,_cTcodeList){
        strT += QString("T%1\n").arg(sValue);
    }
    foreach(auto sValue,_cPcodeList){
        strP += QString(" P%1").arg(sValue);
    }
//    double dRadius = get_radius();
//    double dMaxSpeed = qSqrt(_dWorkAcc*dRadius);
//    if(_dDestSpeed>dMaxSpeed && dRadius!=0.0){
//        _dDestSpeed = dMaxSpeed;
//    }
    strF = QString(" F%1").arg(_dDestSpeed);
    strWork = QString(" work=%1").arg(_cEnableProcess);
    strFastMove = QString(" fast_move=%1").arg(_cFastMoveStd);
    strOutPut = QString(" output=%1").arg(_cEnableOutput);

    foreach(auto pt,_ptComparePos){
        strComparePos += QString(" cpoint(%1,%2)").arg(pt.x()).arg(pt.y());
    }
    QString strLine = strLineIndex+strG+strCoor+strF+strWork+strFastMove+strOutPut+strComparePos+"\n"+strM+strS+strT+strP;
    fileOut << strLine;
}

MotionCoorArcNode::MotionCoorArcNode()
{
    set_node_type(NODE_ELEMENT_ARC);
}

MotionCoorArcNode::~MotionCoorArcNode()
{

}

void MotionCoorArcNode::WriteDataFile(QDataStream &dFile)
{
    MotionCoorBaseNode::WriteDataFile(dFile);
    for (int i = 0; i < AXIS_NUM; i++) {
        dFile << _dCenterPosValue[i];
    }
    for (int i = 0; i < AXIS_NUM; i++) {
        dFile << _dEndPosValue[i];
    }
}

void MotionCoorArcNode::ReadDataFile(QDataStream &dFile)
{
    MotionCoorBaseNode::ReadDataFile(dFile);
    for (int i = 0; i < AXIS_NUM; i++) {
        dFile >> _dCenterPosValue[i];
    }
    for (int i = 0; i < AXIS_NUM; i++) {
        dFile >> _dEndPosValue[i];
    }
}

int MotionCoorArcNode::get_center_pos_value(int nIndex, double &dCoorValue)
{
    if (nIndex >= AXIS_NUM) {
        return 1;
    }
    if (m_bEnableCoorValue[nIndex] == false) {
        return 2;
    }
    dCoorValue = _dCenterPosValue[nIndex];
    return 0;
}

int MotionCoorArcNode::get_end_pos_value(int nIndex, double &dCoorValue)
{
    if (nIndex >= AXIS_NUM) {
        return 1;
    }
    if (m_bEnableCoorValue[nIndex] == false) {
        return 2;
    }
    dCoorValue = _dEndPosValue[nIndex];
    return 0;
}

int MotionCoorArcNode::set_center_pos_value(int nIndex, double dCoorValue)
{
    if (nIndex >= AXIS_NUM) {
        return 1;
    }
    if (m_bEnableCoorValue[nIndex] == false) {
        return 2;
    }
    _dCenterPosValue[nIndex] = dCoorValue;
    return 0;
}

int MotionCoorArcNode::set_end_pos_value(int nIndex, double dCoorValue)
{
    if (nIndex >= AXIS_NUM) {
        return 1;
    }
    if (m_bEnableCoorValue[nIndex] == false) {
        return 2;
    }
    _dEndPosValue[nIndex] = dCoorValue;
    return 0;
}

void MotionCoorArcNode::creat_gcode_file(QTextStream &fileOut, int nCrdIndex)
{

}



MotionCoorCircleNode::MotionCoorCircleNode()
{
    set_node_type(NODE_ELEMENT_CIRCLE);
    _dRadius = 0;
}

MotionCoorCircleNode::~MotionCoorCircleNode()
{

}

void MotionCoorCircleNode::WriteDataFile(QDataStream &dFile)
{
    MotionCoorBaseNode::WriteDataFile(dFile);
    for (int i = 0; i < AXIS_NUM; i++) {
        dFile << _dCenterPosValue[i];
    }
    dFile << _dRadius;
}

void MotionCoorCircleNode::ReadDataFile(QDataStream &dFile)
{
    MotionCoorBaseNode::ReadDataFile(dFile);
    for (int i = 0; i < AXIS_NUM; i++) {
        dFile >> _dCenterPosValue[i];
    }
    dFile >> _dRadius;
}
int MotionCoorCircleNode::get_center_pos_value(int nIndex, double &dCoorValue)
{
    if (nIndex >= AXIS_NUM) {
        return 1;
    }
    if (m_bEnableCoorValue[nIndex] == false) {
        return 2;
    }
    dCoorValue = _dCenterPosValue[nIndex];
    return 0;
}


int MotionCoorCircleNode::set_center_pos_value(int nIndex, double dCoorValue)
{
    if (nIndex >= AXIS_NUM) {
        return 1;
    }
    if (m_bEnableCoorValue[nIndex] == false) {
        return 2;
    }
    _dCenterPosValue[nIndex] = dCoorValue;
    return 0;
}


int MotionCoorCircleNode::set_radius_value(double dRadius)
{
    _dRadius = dRadius;
    return 0;
}

void MotionCoorCircleNode::creat_gcode_file(QTextStream &fileOut, int nCrdIndex)
{

}

MotionMidData::MotionMidData()
{
    clear_coor_enable();
    /*
    //数据从m_BackUpNodeList全部拷贝到此链表，启动加工后以piece或者以curve、layer为最小单位取出数据存放到m_DownloadBufNodeList
    CircleList<MotionBaseNode*> m_MotionNodeList[CRD_NUM];//随着加工过程数据动态变化
    CircleList<MotionBaseNode*> m_FinishNodeList[CRD_NUM];//存放已经运行完成的G代码
    //存放当前正在下压到控制器的数据，等数据运行完此链表数据节点全部存放到m_FinishNodeList
    QList<MotionBaseNode*> m_DownloadBufNodeList[CRD_NUM];//
    QList<MotionBaseNode*> m_BackUpNodeList[CRD_NUM];//原数据备份
    QVector<unsigned char> m_cGcodeLineRunStdList[CRD_NUM];//用于标记G代码行当前运行状态 0.未使用 1.已下载 2.已跑完
    int _nGcodeLineTotalNum = 0;
    */

}

MotionMidData::~MotionMidData()
{
    clear_bk_node_list();
    clear_ps_node_list();
    clear_motion_node_list();
}

void MotionMidData::WriteDataFile(QDataStream& dFile)
{
    for (int i = 0; i < CRD_NUM; i++) {
        int nCount = m_BackUpNodeList[i].count();
        dFile << nCount;
        for (int j = 0; j < nCount; j++) {
            dFile << m_BackUpNodeList[i][j]->get_node_type();
            m_BackUpNodeList[i][j]->WriteDataFile(dFile);
        }
    }
}

void MotionMidData::ReadDataFile(QDataStream& dFile)
{
    clear_motion_node_list();
    clear_bk_node_list();
    clear_ps_node_list();
    for (int i = 0; i < CRD_NUM; i++) {
        int nCount = 0;
        dFile >> nCount;
        for (int j = 0; j < nCount; j++) {
            unsigned char cNodeType = 0;
            dFile >> cNodeType;
            if (cNodeType == NODE_LAYER) {
                MotionLayerNode* pLayerNode = new MotionLayerNode();
                pLayerNode->ReadDataFile(dFile);
                m_BackUpNodeList->append((MotionBaseNode*)pLayerNode);
            }
            else if (cNodeType == NODE_PIECE) {
                MotionPieceNode* pPieceNode = new MotionPieceNode();
                pPieceNode->ReadDataFile(dFile);
                m_BackUpNodeList->append((MotionBaseNode*)pPieceNode);
            }
            else if (cNodeType == NODE_CURVE) {
                MotionCurveNode* pCurveNode = new MotionCurveNode();
                pCurveNode->ReadDataFile(dFile);
                m_BackUpNodeList->append((MotionBaseNode*)pCurveNode);
            }
            else if (cNodeType == NODE_ELEMENT_POLYLINE) {
                MotionCoorPolylineNode* pCoorNode = new MotionCoorPolylineNode();
                pCoorNode->ReadDataFile(dFile);
                m_BackUpNodeList->append((MotionBaseNode*)pCoorNode);
            }
            else if (cNodeType == NODE_ELEMENT_ARC) {
                MotionCoorArcNode* pCoorNode = new MotionCoorArcNode();
                pCoorNode->ReadDataFile(dFile);
                m_BackUpNodeList->append((MotionBaseNode*)pCoorNode);
            }
            else if (cNodeType == NODE_ELEMENT_CIRCLE) {
                MotionCoorCircleNode* pCoorNode = new MotionCoorCircleNode();
                pCoorNode->ReadDataFile(dFile);
                m_BackUpNodeList->append((MotionBaseNode*)pCoorNode);
            }
        }
    }
}

/** 查询轴号是否启用
 * @brief check_coor_enable
 * @param nIndex 轴号，从0数起
 * @return
 */
bool MotionMidData::check_coor_enable(int nIndex, unsigned char nCrd)
{
    if (nCrd >= CRD_NUM) {
        return false;
    }
    if (nIndex >= AXIS_NUM) {
        return false;
    }
    if (nCrd < 0 || nIndex < 0) {
        return false;
    }
    return m_bEnableCoorValue[nCrd][nIndex];
}
/** 设置轴号启用状态
 * @brief set_coor_enable
 * @param nIndex 轴号
 * @param bEnable true.启用 false.不启用
 * @return 0.函数运行正常  非0.异常
 */
int MotionMidData::set_coor_enable(int nIndex, unsigned char nCrd, bool bEnable)
{
    if (nCrd >= CRD_NUM) {
        return 1;
    }
    if (nIndex >= AXIS_NUM) {
        return 2;
    }
    if (nCrd < 0 || nIndex < 0) {
        return 3;
    }
    m_bEnableCoorValue[nCrd][nIndex] = bEnable;
    return 0;
}
/** 清除所有轴的启用状态
 * @brief clear_coor_enable
 */
void MotionMidData::clear_coor_enable(unsigned char nCrd)
{
    if (nCrd >= CRD_NUM) {
        return;
    }

    for (int i = 0; i < CRD_NUM; i++) {
        if (i == nCrd) {
            for (int j = 0; j < AXIS_NUM; j++) {
                m_bEnableCoorValue[i][j] = false;
            }
        }
    }

}

MotionMidData* MotionMidData::get_instance()
{
    return m_instance_motion_middata;
}

void MotionMidData::clear_bk_node_list()
{
    QMutexLocker locker(&_mutex);
    //_mutex.lock();//lxz
    for (int i = 0; i < CRD_NUM; i++) {
        foreach(auto tNode, m_BackUpNodeList[i]) {
            delete tNode;
        }
        m_BackUpNodeList[i].clear();
    }
    //_mutex.unlock();//lxz
}

void MotionMidData::clear_ps_node_list()
{
    QMutexLocker locker(&_mutex);
    //_mutex.lock();
    for (int i = 0; i < CRD_NUM; i++) {
        foreach(auto tNode, m_DownloadBufNodeList[i]) {
            //delete tNode;
        }
        m_DownloadBufNodeList[i].clear();
    }
   // _mutex.unlock();
}

void MotionMidData::clear_motion_node_list()
{
    QMutexLocker locker(&_mutex);
    //_mutex.lock();
    for (int i = 0; i < CRD_NUM; i++) {
        m_MotionNodeList[i].RemoveAll();
    }
    //_mutex.unlock();
}

void MotionMidData::clear_finish_node_list()
{
    QMutexLocker locker(&_mutex);
    //_mutex.lock();
    for (int i = 0; i < CRD_NUM; i++) {
        m_FinishNodeList[i].RemoveAll();
    }
    //_mutex.unlock();
	}

void MotionMidData::prepare_process_data()
{
    clear_bk_node_list();
    clear_ps_node_list();
    clear_motion_node_list();
    clear_finish_node_list();
}

void MotionMidData::reset_gcode_std_vec(int nGcodeLineNum)
{
    QMutexLocker locker(&_mutex);
    //_mutex.lock();
    _nGcodeLineTotalNum = nGcodeLineNum;
    for(int i=0;i<CRD_NUM;i++){
        m_cGcodeLineRunStdList[i].resize(nGcodeLineNum);
        for(int j=0;j<nGcodeLineNum;j++){
            m_cGcodeLineRunStdList[i][j]=0;
        }
    }
    //_mutex.unlock();
}

unsigned char MotionMidData::get_gcode_std_vec(int nLineIndex, int nCrdIndex)
{
    QMutexLocker locker(&_mutex);
    //_mutex.lock();
    if(nLineIndex>=_nGcodeLineTotalNum){
        return 0;
    }
    return m_cGcodeLineRunStdList[nCrdIndex][nLineIndex];
}

void MotionMidData::set_cur_download_index(int nCrdIndex, int nStardIndex, int nEndIndex)
{
    QMutexLocker locker(&_mutex);
    //_mutex.lock();
    for(int j=nStardIndex;j<=nEndIndex;j++){
        m_cGcodeLineRunStdList[nCrdIndex][j]=1;
    }
    //_mutex.unlock();
}

void MotionMidData::set_cur_run_index(int nCrdIndex, int nCurCmdIndex)
{
    QMutexLocker locker(&_mutex);
    //_mutex.lock();
    for(int j=0;j<=nCurCmdIndex;j++){
        if(m_cGcodeLineRunStdList[nCrdIndex][j]==1){
            m_cGcodeLineRunStdList[nCrdIndex][j]=2;
        }
    }
    //_mutex.unlock();
}

void MotionMidData::append_bk_node(MotionBaseNode *pBaseNode)
{
    m_BackUpNodeList->append(pBaseNode);
}

/** 生成G代码文本，用于查看mid数据
 * @brief MotionMidData::creat_gcode_file
 * @param strPath
 * @return
 */
int MotionMidData::creat_gcode_file(QString strPath, int nCrdIndex)
{
    int nRes = 0;
    QFile file(strPath);
    if(file.exists()){
        file.remove();
    }
    file.open(QIODevice::WriteOnly|QIODevice::Truncate);//Truncate表示清空文件再写入
    QTextStream fileOut(&file);
    fileOut.setCodec("UTF-8");
    fileOut << "G0 G17 G40 G21 G54 \n";
    fileOut << "G90 \n";

    int nLen = m_BackUpNodeList[nCrdIndex].count();
    for(int i=0;i<nLen;i++){
        MotionBaseNode* pBaseNode = m_BackUpNodeList[nCrdIndex][i];
        pBaseNode->creat_gcode_file(fileOut,nCrdIndex);
    }
    fileOut << "M30";
    file.close();
    return nRes;
}


/**
 * @brief MotionMidData::get_curve
 * @param nCurveIndex 当前曲线编号
 * @param nStartLineIndex 当前曲线在中间数据总链表里的起始行号
 * @param nCrdIndex 坐标系编号
 * @return
 */
int MotionMidData::get_curve(int & nCurveIndex, int &nStartLineIndex, int nCrdIndex)
{
    int nRet = -1;
    int nEnableGetData = 0;
    int nLen = m_BackUpNodeList[nCrdIndex].count();
    m_DownloadBufNodeList[nCrdIndex].clear();
    if(nStartLineIndex==nLen){  //
        return -2;
    }
    for(int i=nStartLineIndex;i<nLen;i++){
        MotionBaseNode* pBaseNode = m_BackUpNodeList[nCrdIndex][i];
        if(pBaseNode->get_node_type()==NODE_CURVE){
            MotionCurveNode * pCurveNode = (MotionCurveNode*)pBaseNode;
            nCurveIndex = pCurveNode->get_curve_index();
            if(pCurveNode->get_curve_type()==0){//表示碰到曲线数据起始
                //后续再碰到曲线数据末尾之前，数据都是提取出来存放到DownLoadNodeList
                nEnableGetData = 1;
                m_DownloadBufNodeList[nCrdIndex].append(pBaseNode);
            }
            else if(pCurveNode->get_curve_type()==1){//表示碰到曲线数据末尾，结束提取数据

                m_DownloadBufNodeList[nCrdIndex].append(pBaseNode);
                nRet = 0;//表示顺利获取到一条曲线的完整数据
                nEnableGetData = 0;
                nStartLineIndex = i+1;
                break;  //每次只取一条曲线的数据，存放到downlod链表中
            }
        }
        else{
            if(nEnableGetData==1){
                m_DownloadBufNodeList[nCrdIndex].append(pBaseNode);
                nRet = 1;
            }
        }

    }
    return nRet;
}

int MotionMidData::get_piece(int &nPieceIndex, int nCrdIndex)
{
    int nRet = -1;
    int nEnableGetData = 0;
    int nLen = m_BackUpNodeList[nCrdIndex].count();
    m_DownloadBufNodeList[nCrdIndex].clear();
    for(int i=nPieceIndex;i<nLen;i++){
        MotionBaseNode* pBaseNode = m_BackUpNodeList[nCrdIndex][i];
        if(pBaseNode->get_node_type()==NODE_PIECE){
            MotionPieceNode * pPieceNode = (MotionPieceNode*)pBaseNode;
            if(pPieceNode->get_piece_type()==0){//表示碰到曲线数据起始
                //后续再碰到曲线数据末尾之前，数据都是提取出来存放到DownLoadNodeList
                nEnableGetData = 1;
                m_DownloadBufNodeList[nCrdIndex].append(pBaseNode);
            }
            else if(pPieceNode->get_piece_type()==1){//表示碰到曲线数据末尾，结束提取数据

                m_DownloadBufNodeList[nCrdIndex].append(pBaseNode);
                nRet = 0;//表示顺利获取到一条曲线的完整数据
                nEnableGetData = 0;
                nPieceIndex = i+1;
                break;  //每次只取一条曲线的数据，存放到downlod链表中
            }
        }
        else{
            if(nEnableGetData==1){
                m_DownloadBufNodeList[nCrdIndex].append(pBaseNode);
            }
        }

    }
    return nRet;
}

int MotionMidData::get_group(int &nGroupIndex, int nCrdIndex)
{
    int nRet = -1;
    int nEnableGetData = 0;
    int nLen = m_BackUpNodeList[nCrdIndex].count();
    m_DownloadBufNodeList[nCrdIndex].clear();
    for(int i=nGroupIndex;i<nLen;i++){
        MotionBaseNode* pBaseNode = m_BackUpNodeList[nCrdIndex][i];
        if(pBaseNode->get_node_type()==NODE_GROUP){
            MotionPieceNode * pPieceNode = (MotionPieceNode*)pBaseNode;
            if(pPieceNode->get_piece_type()==0){//表示碰到曲线数据起始
                //后续再碰到曲线数据末尾之前，数据都是提取出来存放到DownLoadNodeList
                nEnableGetData = 1;
                m_DownloadBufNodeList[nCrdIndex].append(pBaseNode);
            }
            else if(pPieceNode->get_piece_type()==1){//表示碰到曲线数据末尾，结束提取数据

                m_DownloadBufNodeList[nCrdIndex].append(pBaseNode);
                nRet = 0;//表示顺利获取到一条曲线的完整数据
                nEnableGetData = 0;
                nGroupIndex = i+1;
                break;  //每次只取一条曲线的数据，存放到downlod链表中
            }
        }
        else{
            if(nEnableGetData==1){
                m_DownloadBufNodeList[nCrdIndex].append(pBaseNode);
            }
        }

    }
    return nRet;}

/** 获取POLYLINE类型曲线的对应贴胶机G代码N节点坐标
 * @brief MotionMidData::get_bk_polyline_node
 * @param nIndex 对应G代码的N码，从0开始
 * @param Point
 * @param nCrdIndex
 * @return
 */
int MotionMidData::get_bk_polyline_NPoint(int nIndex, QPointF &PointF, int nCrdIndex)
{
    int nRet = 0;
    int nLen = m_BackUpNodeList[nCrdIndex].count();
    if(nLen==0){
        return -1;//链表为空
    }
    for(int i=0;i<nLen;i++){
        MotionBaseNode* pBaseNode = m_BackUpNodeList[nCrdIndex][i];
        if(pBaseNode->get_node_type()==NODE_ELEMENT_POLYLINE){
            MotionCoorPolylineNode * pPolylineNode = (MotionCoorPolylineNode*)pBaseNode;
            if(pPolylineNode->get_line_index()==nIndex){
                double dX,dY;
                pPolylineNode->get_coor_value(0,dX);
                PointF.setX(dX);
                pPolylineNode->get_coor_value(1,dY);
                PointF.setY(dY);
                break;
            }
        }
    }

    return nRet;
}

int MotionMidData::get_download_data(QList<MotionBaseNode *> &tDownloadBufNodeList, int nCrdIndex)
{
    int nRet = 0;
    int nLen = m_DownloadBufNodeList[nCrdIndex].count();
    for(int i=0;i<nLen;i++){
        tDownloadBufNodeList.append(m_DownloadBufNodeList[nCrdIndex][i]);
    }
    return nRet;
}








