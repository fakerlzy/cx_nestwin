#ifndef DATABASE_H
#define DATABASE_H

#include "LightDB/MxElementId.h"
#include "LightDB/MxElementTable.h"

#include <memory>
#include <unordered_map>
#include <string>

class MxElement;

class BASESTRUCT_EXPORT MxDatabase : public std::enable_shared_from_this<MxDatabase>
{
public:
    MxDatabase();
    ~MxDatabase();

public:
    static std::shared_ptr<MxDatabase> create();

    template <typename DeriveElement>
    std::shared_ptr<DeriveElement> addElement(std::shared_ptr<DeriveElement> deriveElement)
    {
        if (deriveElement)
        {
            return std::static_pointer_cast<DeriveElement>(addElement_impl(deriveElement));
        }
        return nullptr;
    }

    template <typename DeriveElement>
    std::shared_ptr<DeriveElement> addElement(std::shared_ptr<DeriveElement> deriveElement, MxElementId id)
    {
        if (deriveElement)
        {
            return std::static_pointer_cast<DeriveElement>(addElement_impl(deriveElement));
        }
        return nullptr;
    }

    std::weak_ptr<MxElement> getElement(MxElementId id);

    std::vector<MxElementId> getElementIdsByCategory(const int categoryId);
    std::vector<std::weak_ptr<MxElement>> getElementsByCategory(const int categoryId);

private:
    std::weak_ptr<MxElementTable> getElementTable();
    std::shared_ptr<MxElement> addElement_impl(std::shared_ptr<MxElement> pElement);
    std::shared_ptr<MxElement> addElement_impl(std::shared_ptr<MxElement> pElement, MxElementId id);

private:
    std::unordered_map<std::string, MxElementId> m_elemMap;
    std::shared_ptr<MxElementTable> m_pElemTable;
};

#endif
