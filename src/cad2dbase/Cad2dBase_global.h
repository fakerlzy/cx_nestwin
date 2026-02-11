#ifndef CAD2DBASE_GLOBAL_H
#define CAD2DBASE_GLOBAL_H

#include <QtCore/qglobal.h>

// operation
constexpr const char* OP_POINT = "Point";
constexpr const char* OP_LINE = "Line";
constexpr const char* OP_POLYLINE = "Polyline";
constexpr const char* OP_SQUARE = "Square";
constexpr const char* OP_POLYGON = "Polygon";
constexpr const char* OP_CIRCLE = "Circle";
constexpr const char* OP_ELLIPSE = "Ellipse";
constexpr const char* OP_RECTANGLE = "Rectangle";
constexpr const char* OP_ARC_RECTANGLE = "ArcRectangle";
constexpr const char* OP_RUNWAY_RECTANGLE = "RunwayRectangle";
constexpr const char* OP_SPLINE = "Spline";
constexpr const char* OP_TEXT = "Text";
constexpr const char* OP_IMAGE = "Image";

constexpr const char* OP_3PT_ARC = "3PtArc";
constexpr const char* OP_SCAN_ARC = "ScanArc";
constexpr const char* OP_SINGLE_LINE = "Singleline";
constexpr const char* OP_MEASURE_DIST = "MeasureDist";
constexpr const char* OP_MEASURE_CURVE = "MeasureCurve";
constexpr const char* OP_MODIFY_START = "ModifyStart";
constexpr const char* OP_SET_BRIDGE = "SetBridge";
constexpr const char* OP_SET_BREAK_LINE = "SetBreakLine";
constexpr const char* OP_SET_BREAK_POINT = "SetBreakPoint";
constexpr const char* OP_SELECT_PROCESS = "SelectProcess";
constexpr const char* OP_CUT_SURPLUS = "CutSurplus";
constexpr const char* O_EXTEND_CURVE = "ExtendCurve";
constexpr const char* OP_CHAMFER = "Chamfer";
constexpr const char* OP_MANUAL_COOL_PT = "ManualCoolPt";
constexpr const char* OP_SET_STOP_POS = "SetStopPos";
constexpr const char* OP_SET_MOVE_POS = "SetMovePos";
constexpr const char* OP_EXTEND_CURVE = "ExtendCurve";

constexpr const char* OP_EMPTY = "";
constexpr const char* OP_COPY = "Copy";
constexpr const char* OP_COPY_IMPORT = "CopyImport";
constexpr const char* OP_VIEW_RECT = "Viewrect";
constexpr const char* OP_SEL_NULL = "SelNull";
constexpr const char* OP_SEL_MOVE = "SelMove";
constexpr const char* OP_SEL_DRAG = "SelDrag";
constexpr const char* OP_SEL_ROTATE = "SelRotate";
constexpr const char* OP_SEL_DELETE = "SelDelete";

#if defined(CAD2DBASE_LIBRARY)
#  define CAD2DBASE_EXPORT Q_DECL_EXPORT
#else
#  define CAD2DBASE_EXPORT Q_DECL_IMPORT
#endif

#endif // CAD2DBASE_GLOBAL_H
