#ifndef ELEMENT_H
#define ELEMENT_H

#include "LightDB/MxDatabase.h"
#include "LightDB/MxElementId.h"

#include <any>
#include <map>
#include <memory>
#include <vector>

class MxDatabase;
class MxElementTable;

class BASESTRUCT_EXPORT MxElement
{
public:
    MxElement();
    MxElement(std::weak_ptr<MxDatabase> pDb);

    virtual ~MxElement();
    virtual MxElementId getCategoryId() const;

    MxElementId getId();
    std::weak_ptr<MxDatabase> getDatabase();

protected:
    std::weak_ptr<MxDatabase> m_pDb;

private:

    void setDatabase(std::weak_ptr<MxDatabase> pDb);

    friend MxElementTable;
    void setId(const MxElementId& id);
    MxElementId m_id;
};

#endif
