#ifndef ELEMENT_REC_H
#define ELEMENT_REC_H

#include "LightDB/MxElement.h"

class BASESTRUCT_EXPORT MxElementRec
{
public:
    MxElementRec(MxElementId id);
    MxElementRec(const MxElementRec& elemRec);

    virtual ~MxElementRec();
    inline bool operator<(const MxElementRec& elemRec) const { return m_id < elemRec.m_id; }

    std::weak_ptr<MxElement> getElement() const;
    void setElement(std::shared_ptr<MxElement> pElement);

    MxElementId getCategoryId() const;

public:
    MxElementId getId() const;
    void setId(MxElementId id);

protected:
private:
    MxElementId m_id;
    mutable std::shared_ptr<MxElement> m_pElement;
};

#endif
