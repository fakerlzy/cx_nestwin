#include "CircleList.h"




//=======================================================================
// Description : 构造函数，创建双向链表表头结点，并赋值当前结点为空。
// Parameters  : Type类型的数据，由于表头结点中的数据不会被使用，
//				 因此该数据可以为任何不在后继结点中使用的数据即可。
// Returns     : 无
// Supplement  : 无
//========================================================================
template<class Type> CircleList<Type>::CircleList(Type Val)
{
    m_first = new CDbNode<Type>(Val);
    m_first->m_llink = m_first->m_rlink = m_first;
    m_current = m_first;
    m_tmpFirst = m_tmpCurrent = m_first;

    m_nNodes = 0;
}

template<class Type> CircleList<Type>::CircleList()
{
    //Type Val;

    //m_first = new CDbNode<Type>(Val);
    m_first = new CDbNode<Type>();
    m_first->m_llink = m_first->m_rlink = m_first;
    m_current = m_first;
    m_tmpFirst = m_tmpCurrent = m_first;
    m_nNodes = 0;
}

//=========================================================================
// Description : 排序函数，对各个结点进行排序，并删除相同的节点
// Parameters  : 无
// Returns    : 无
// Supplement  : 无
//=========================================================================
template<class Type> void CircleList<Type>::Sort()
{
    CDbNode <Type>*s;
    CDbNode <Type>*t;
    int s1, s2 = 0;
    First();
    if(m_current==m_first)
    {
        return ;
    }
    else
    {
        for(s1=Getlength(); s1>0; s1--)
        {
            while(m_current!=m_first)
            {
                if(m_current->m_data<m_current->m_rlink->m_data)
                {
                    s = m_current;
                    t = m_current->m_rlink;
                    m_current->m_llink->m_rlink = t;
                    t->m_rlink->m_llink = s;
                    s->m_rlink = t->m_rlink;
                    t->m_llink = s->m_llink;
                    s->m_llink = t;
                    t->m_rlink = s;

                }
                Next();
            }
            First();
        }
        return ;
    }
}
//=========================================================================
// Description : 析构函数，删除各个结点，并释放其使用的内存空间。
// Parameters  : 无
// Returns    : 无
// Supplement  : 无
//=========================================================================
template<class Type> CircleList<Type>::~CircleList()
{
    RemoveAll();
    if(m_first!=NULL)
    {
        delete m_first;
        m_first = NULL;
    }
}

//===========================================================================
// Description : 该函数计算双向链表长度，并返回长度值。
// Parameters  : 无
// Returns     : 无
// Supplement  : 无
//===========================================================================
template<class Type> int CircleList<Type>::Getlength() const
{
    int nCount = 0;
    if(m_first!=NULL)
    {
        CDbNode<Type> * p = m_first->m_rlink;
        while (p != m_first)
        {
            p = p->m_rlink;
            nCount++;
        }
    }
    return nCount;
}

//============================================================================
// Description : 该函数从链表开始位置寻找结点数据等于target的结点。
// Parameters  : Type 类型数据的引用。
// Returns     : 若找到满足条件的结点则返回1，并且m_current指向该结点，
//     若没有找到则返回0。
// Supplement  : 无
//============================================================================
template<class Type> int CircleList<Type>::Find(const Type& target)
{
    CDbNode<Type> * p = m_first->m_rlink;
    while(p != m_first && p->m_data != target)
    {
        p = p->m_rlink;
    }
    if(p != m_first)
    {
        m_current = p;
        return 1;
    }
    return 0;
}

//===============================================================================
// Description : 该函数判断双向链表是否为空。
// Parameters  : 无
// Returns     : 若链表为空则返回1，否则返回0。
// Supplement  : 无
//================================================================================
template<class Type> int CircleList<Type>::Isempty() const
{
    if(NULL==m_first) return 1;
    if (m_nNodes <= 0) return 1;
    if (m_first->m_rlink == m_first || m_first->m_rlink==NULL)
    {
        return 1;
    }
    return 0;
}

//===============================================================================
// Description : 获取当前结点中的数据。
// Parameters  : 无
// Returns     : 返回Type 类型的数据。
// Supplement  : 无
//================================================================================
template<class Type> Type CircleList<Type>::Getdata() const
{
    return m_current->m_data;
}

//===============================================================================
// Description : 使当前结点指针指向表头结点。
// Parameters  : 无
// Returns     : 无
// Supplement  : 无
//================================================================================
template<class Type> void CircleList<Type>::Firster()
{
    m_current = m_first;
}

//===============================================================================
// Description : 使当前结点指针指向第一个结点。
// Parameters  : 无
// Returns     : 若链表非空并且当前结点指针已经指向第一个结点则返回1，否则返回0。
// Supplement  : 无
//================================================================================
template<class Type> int CircleList<Type>::First()
{
    if (1 != Isempty())
    {
        m_current = m_first->m_rlink;
        return 1;
    }
    m_current = m_first;
    return 0;
}
template<class Type> int CircleList<Type>::tmpFirst()
{
    if (1 != Isempty())
    {
        m_tmpCurrent = m_tmpFirst->m_rlink;
        return 1;
    }
    m_tmpCurrent = m_tmpFirst;
    return 0;
}
//===============================================================================
// Description : 使当前结点指针指向最后一个结点。
// Parameters  : 无
// Returns     : 若链表非空并且当前结点指针已经指向最后一个结点则返回1，否则返回0。
// Supplement  : 无
//================================================================================
template<class Type> int CircleList<Type>::Last()
{
    m_current = m_first->m_llink;
    return 0;
}

//===============================================================================
// Description : 使当前结点指针指向当前结点的后继结点。
// Parameters  : 无
// Returns     : 若当前结点有后继结点且当前结点指针已经指向后继结点则返回1，否则返回0。
// Supplement  : 无
//================================================================================
template<class Type> int CircleList<Type>::Next()
{
    if (m_current->m_rlink != m_first)
    {
        m_current = m_current->m_rlink;
        return 1;
    }
    else
    {
        m_current = m_first;
        return 0;
    }
}
template<class Type> int CircleList<Type>::tmpNext()
{
    if (m_tmpCurrent->m_rlink != m_tmpFirst)
    {
        m_tmpCurrent = m_tmpCurrent->m_rlink;
        return 1;
    }
    else
    {
        m_tmpCurrent = m_tmpFirst;
        return 0;
    }
}

//===============================================================================
// Description : 使当前结点指针指向当前结点的前驱结点。
// Parameters  : 无
// Returns     : 若当前结点有前驱结点且当前结点指针已经指向前驱结点则返回1，否则返回0。
// Supplement  : 无
//================================================================================
template<class Type> int CircleList<Type>::Previous()
{
    if (m_current->m_llink != m_first)
    {
        m_current = m_current->m_llink;
        return 1;
    }
    m_current = m_first;
    return 0;
}

//===============================================================================
// Description : 在当前结点后插入新的结点。
// Parameters  : Type类型变量的引用，作为新结点的结点数据。
// Returns     : 无
// Supplement  : 无
//================================================================================
template<class Type> void CircleList<Type>::Insert(const Type& value)
{
    if (1==Isempty())
    {
        m_first->m_rlink = m_first->m_llink = m_current = new CDbNode<Type>(value, m_first, m_first);
    }
    else
    {
        m_current->m_rlink = new CDbNode<Type>(value, m_current, m_current->m_rlink);
        m_current = m_current->m_rlink;
    }
    m_nNodes++;
    m_current->m_rlink->m_llink = m_current;
}

//===============================================================================
// Description : 删除当前结点。
// Parameters  : 无
// Returns     : 无
// Supplement  : 无
//================================================================================
template<class Type> void CircleList<Type>::Remove()
{
    if (NULL != m_current)
    {
        CDbNode<Type> * p = m_current;
        m_current = p->m_rlink;
        m_current->m_llink = p->m_llink;
        p->m_llink->m_rlink = m_current;
        delete p;
        m_nNodes--;
    }
}
template<class Type> void CircleList<Type>::RemoveAll()
{
    if(Isempty() == 1)
    {
        return ;
    }
    First();
    while(m_current != m_first)
    {
        Remove();
    }
    m_nNodes = 0;
}
//===============================================================================
// Description : 在最后一个结点后插入一个新结点。
// Parameters  : Type类型变量的引用，作为新结点的结点数据。
// Returns     : 无
// Supplement  : 无
//================================================================================
template<class Type> void CircleList<Type>::Add(const Type& value)
{
    if(NULL==m_first)
    {
        return;
    }
    CDbNode<Type> *p = m_first->m_llink;
    if(1==Isempty())
    {
        m_first->m_rlink = m_first->m_llink = m_current = new CDbNode<Type>(value,m_first,m_first);
    }
    else
    {
        p->m_rlink = m_first->m_llink = new CDbNode<Type>(value,p,m_first);
    }
    m_nNodes++;
}

//===============================================================================
// Description : 获取当前节点在链表中的节点号（相对于首节点）
// Parameters  : 无
// Returns     : 返回节点号
// Supplement  : 无
//================================================================================
template<class Type> int CircleList<Type>::GetIndex()
{
    int idx = -1;
    CDbNode<Type> * p = m_first;
    while(p != m_current)
    {
        p = p->m_rlink;
        idx++;
    }
    return idx;
}

//============================================================================
// Description : 将m_current指向节点号为idx的节点
// Parameters  : idx为目标节点号(相对于首节点)
// Returns     : -1节点号idx超出范围，0正常
// Supplement  : 无
//============================================================================
template<class Type> int CircleList<Type>::SetIndex(int idx)
{
    if(CmpLen(idx)<0)
        return -1;

    int num = -1;
    CDbNode<Type> * p = m_first;
    while(idx != num)
    {
        p = p->m_rlink;
        num++;
    }
    m_current = p;
    return 0;
}

//==================================================================================
//Description : 将当前节点前移
//Parameters  : 无
//Returns     : 无
//Supplement  : 无
//==================================================================================
template<class Type> void CircleList<Type>::MovePrevious()
{
    if((NULL==m_current)||(NULL==m_current->m_llink))
    {
        return;
    }

    if((m_current==m_first)||(m_current->m_llink==m_first))
    {
        return;
    }

    CDbNode<Type> *p1,*p2,*p3,*p4;
    p1 = m_current->m_llink->m_llink;
    p2 = m_current->m_llink;
    p3 = m_current;
    p4 = m_current->m_rlink;

    p1->m_rlink = p3;
    p3->m_llink = p1;
    p3->m_rlink = p2;

    p2->m_llink = p3;
    p2->m_rlink = p4;
    p4->m_llink = p2;

    m_current = p3;
}

//==================================================================================
//Description : 将当前节点后移
//Parameters  : 无
//Returns     : 无
//Supplement  : 无
//==================================================================================
template<class Type> void CircleList<Type>::MoveNext()
{
    if((NULL==m_current)||(NULL==m_current->m_rlink)||(m_current==m_first))
    {
        return;
    }

    if((m_current==m_first->m_llink)||(m_current->m_rlink==m_first))
    {
        return;
    }

    CDbNode<Type> *p1,*p2,*p3,*p4;
    p1 = m_current->m_llink;
    p2 = m_current;
    p3 = m_current->m_rlink;
    p4 = p3->m_rlink;

    p1->m_rlink = p3;
    p3->m_llink = p1;
    p3->m_rlink = p2;

    p2->m_llink = p3;
    p2->m_rlink = p4;
    p4->m_llink = p2;

    m_current = p2;
}

//=========================================================================
// Description : 倒序排列函数
// Parameters  : 无
// Returns     : 无
// Supplement  : 无
//=========================================================================
template<class Type> void CircleList<Type>::Reverse()
{
    CDbNode <Type>* pCur;
    CDbNode <Type>* pNext;
    CDbNode<Type> *p1,*p2;

    pCur = m_first;
    pNext = m_first->m_rlink;
    if(pCur==pNext)
        return;

    //左右指针对调
    p1 = pCur->m_llink;
    p2 = pCur->m_rlink;
    pCur->m_llink = p2;
    pCur->m_rlink = p1;

    while(pNext!=m_first)
    {
        pCur = pNext;
        pNext = pNext->m_rlink;

        //左右指针对调
        p1 = pCur->m_llink;
        p2 = pCur->m_rlink;
        pCur->m_llink = p2;
        pCur->m_rlink = p1;
    }
}

//=========================================================================
// Description : 指定节点为首节点
// Parameters  : 无
// Returns     : 无
// Supplement  : 无
//=========================================================================
template<class Type> void CircleList<Type>::SetFirst(int idx)
{
    if(idx<=0)
    {
        return;
    }

    if(CmpLen(idx)<=0)
    {
        return;
    }

    int nIndex = 0;

    CDbNode<Type> *p = m_first->m_rlink;

    CDbNode<Type> *p1,*p2;

    while(nIndex<idx)
    {
        p1 = m_first->m_llink;
        p2 = p;
        p = p->m_rlink;

        p1->m_rlink = p2;
        p2->m_llink = p1;

        m_first->m_llink = p2;
        m_first->m_rlink = p;

        p2->m_rlink = m_first;

        if(p==m_first)
            break;

        nIndex++;
    }
    p->m_llink = m_first;
}

//=========================================================================
// Description : 移动指定节点到目标位置
// Parameters  : 无
// Returns     : 无
// Supplement  : 无
//=========================================================================
template<class Type> void CircleList<Type>::MoveToIndex(int idx,int tarIdx)
{
    if((idx<0)||(tarIdx<0))
        return;

    if(idx==tarIdx)
        return;

    if((CmpLen(idx)<=0)||(CmpLen(tarIdx)<=0))
        return;

    //得到要移动节点
    int nIndex = 0;
    CDbNode<Type> *pIdx = m_first->m_rlink;
    while(pIdx!=m_first)
    {
        if(nIndex==idx)
            break;
        pIdx = pIdx->m_rlink;
        nIndex++;
    }

    //得到移动的方向
    //n小于0,向左移，大于0，向右移
    //n为移动次数
    int n = tarIdx-idx;

    nIndex = 0;
    CDbNode<Type> *p1,*p2;

    if(n<0)	//向左移
    {
        while(nIndex!=n)
        {
            p1 = pIdx->m_llink;
            p2 = pIdx->m_rlink;
            if(p1==m_first)
                break;

            pIdx->m_llink = p1->m_llink;
            pIdx->m_rlink = p1;
            p1->m_llink->m_rlink = pIdx;

            p1->m_llink = pIdx;
            p1->m_rlink = p2;

            p2->m_llink = p1;

            nIndex--;
        }
    }
    else	//向右移
    {
        while(nIndex!=n)
        {
            p1 = pIdx->m_llink;
            p2 = pIdx->m_rlink;
            if(p2==m_first)
                break;

            pIdx->m_llink = p2;
            pIdx->m_rlink = p2->m_rlink;
            p2->m_rlink->m_llink = pIdx;

            p1->m_rlink = p2;

            p2->m_llink = p1;
            p2->m_rlink = pIdx;
            nIndex++;
        }
    }
}

template<class Type> int CircleList<Type>::CmpLen(int nLen)
{
    if(NULL==m_first)
    {
        return 1;
    }

    int nIdx = 0;
    CDbNode<Type> *p = m_first->m_rlink;

    while(p!=m_first)
    {
        nIdx++;
        if(nIdx>nLen)
        {
            return 1;
        }
        p = p->m_rlink;
    }

    return (nIdx<nLen) ? (-1):(0);
}

template<class Type> int CircleList<Type>::GetData(int idx,Type &data)
{
    if((1==Isempty())||(idx>Getlength()))
    {
        return -1;
    }

    int num = -1;
    CDbNode<Type> * p = m_first;
    while(idx != num)
    {
        p = p->m_rlink;
        num++;
    }
    data = p->m_data;
    return 0;
}

//设置指定节点的数据
template<class Type> int CircleList<Type>::SetData(int idx,Type data)
{
    if((1==Isempty())||(idx>Getlength()))
    {
        return -1;
    }

    int num = -1;
    CDbNode<Type> * p = m_first;
    while(idx != num)
    {
        p = p->m_rlink;
        num++;
    }
    p->m_data = data;
    return 0;
}
