#include "DataBasic/CommonHeader.h"

// 进行static变量初始化
CadPaintPara* CadPaintPara::m_instance = new CadPaintPara;

CadPaintPara::CadPaintPara() : m_scale(0), m_nDrawIndex(0) {
}