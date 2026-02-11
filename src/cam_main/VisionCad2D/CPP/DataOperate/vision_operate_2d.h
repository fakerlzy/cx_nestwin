#ifndef VISIONDATAOPERATE
#define VISIONDATAOPERATE

#include "BaseModule.h"
#include "../../Cad2D/CPP/DataDraw/data_draw.h"
#include "../../Cad2D/CPP/DataSource/data_source.h"
#include "../../Cad2D/CPP/DataOperate/data_operate.h"

class VisionDataOperate : public DataOperate
{
    Q_OBJECT
public:
    VisionDataOperate(QString id, QString module_id = "do_"); //do代表data_operate，需要和前面的id拼接
    ~VisionDataOperate();

    /******************************** 初始化部分 **********************************/
public:
    void handle_cmd(QString cmd);
    void init();
};

#endif // VISIONDATAOPERATE
