#ifndef ELEMENT_TABLE_H
#define ELEMENT_TABLE_H

#include <set>
#include <stdint.h>
#include <unordered_map>
#include <memory>

#include "BaseStruct_global.h"

class MxDatabase;
class MxElementRec;
class MxElementId;
class MxElemIdManager;
class MxElement;

class BASESTRUCT_EXPORT MxElementTable
{
public:
    MxElementTable();
    ~MxElementTable();

    void deleteElement(const MxElementId& id);
    std::weak_ptr<MxElement> getElement(const MxElementId& id) const;
    const MxElementRec* getElemRec(const MxElementId& id) const;

    std::vector<std::weak_ptr<MxElement>> getElementsByCategory(const MxElementId& categoryId);
    std::vector<MxElementId> getElementIdsByCategory(const MxElementId& categoryId);

private:
    void addElement(std::shared_ptr<MxElement> pElement, std::weak_ptr<MxDatabase> pDoc);
    void addElement(std::shared_ptr<MxElement> pElement, std::weak_ptr<MxDatabase> pDoc, MxElementId id);

    MxElementRec& addToElemRecs(const MxElementId& id);
    const MxElementRec* findInHashTable(const MxElementId& id) const;
    void addToHashTable(const MxElementRec* pElem) const;
    void deleteFromHashTable(const MxElementId& id) const;
    void deleteFromElemSet(const MxElementId& id);

private:
    std::set<MxElementRec> m_elemSet;
    friend MxDatabase;
    mutable std::unordered_map<std::int64_t, const MxElementRec*> m_elemHashTable;
    std::unique_ptr<MxElemIdManager> m_pElemIdManager;
};

#endif
