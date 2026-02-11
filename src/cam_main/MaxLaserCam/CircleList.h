#ifndef __CIRCLELIST_H__
#define __CIRCLELIST_H__

#define NULL 0

template<class Type> class CircleList;

//==============================================================
// Description  : 定义双向链表结点类，结点中的数据包括
//      左右指针和具体数据。
//==============================================================
template<class Type>class CDbNode
{
 public:
	 // 该结点类中只需要两个构造函数
	 CDbNode(Type value, CDbNode<Type>* left, CDbNode<Type>* right)
		 : m_data(value), m_llink(left), m_rlink(right){}
	 CDbNode(Type value) : m_data(value), m_llink(NULL), m_rlink(NULL){}
	 CDbNode()
	 {
		 //m_data = Type Val;
		 m_llink = NULL;
		 m_rlink = NULL;
	 }
	 ~CDbNode()
	 {

     }
 public:
	 Type m_data;       // 双向链表结点数据
	 CDbNode<Type> * m_llink, * m_rlink;  // 指向双向链表前驱和后继结点的指针
};


//==============================================================
// Description  : 定义双向链表类，该类中包含了对双向链表进行操作
//      的各种方法。
//==============================================================
template<class Type> class CircleList
{
 public:
     CircleList(Type Val);					// 建立双向链表的表头结点，该结点中的数据
     // 必须为后继结点中不使用的值
     CircleList();
     ~CircleList();
     int Getlength() const;				// 计算双向链表的结点数(即双向链表的长度)
     int Isempty() const;				// 判断双向链表是否为空
     int Find(const Type& target);		// 在双向链表中寻找给定值的结点
     Type Getdata() const;				// 获取结点中的数据
     void Firster();					// 使当前结点的指针指向表头结点
     int First();						// 当前结点指向双向链表的第一个结点
     int Last();						// 当前结点指向双向链表的最后一个结点
     int Next();						// 当前结点指向本身的后继结点
     int Previous();					// 当前结点指向本身的前驱结点
     void Insert(const Type& value);	// 在当前位置插入一个包含有value值的新结点
     void Remove();						// 删除当前结点

     void RemoveAll();					//删除全部节点数据
     void Sort();
     void Add(const Type& value);		//在最后一个结点后插入一个包含value的新结点
     int GetIndex();
     int SetIndex(int idx);

     void MovePrevious();				//将当前节点前移
     void MoveNext();					//将当前节点后移

     void Reverse();					//倒序排列
     void SetFirst(int idx);			//将第idx节点设置为第一个节点，之前的节点依次移到链表尾
                                        //主要用于封闭节点链表指定首节点用途
     void MoveToIndex(int idx,int tarIdx);//移动指定节点到目标位置

     int CmpLen(int nLen);			    //比较长度:
                                        //小于0则表示链表长度小于该长度
                                        //等于0则表示链表长度等于该长度
                                        //大于0则表示链表长度大于该长度

    int GetData(int idx,Type &data);	//获取指定节点的数据
    int SetData(int idx,Type data);		//设置指定节点的数据

    int tmpFirst();
    int tmpNext();
 public:
     CDbNode<Type> * m_first, * m_current;
     CDbNode<Type> * m_tmpFirst, *m_tmpCurrent;//用于多线程防止指针冲突
 public:
     int m_nNodes;
};



#endif // __CIRCLELIST_H__
