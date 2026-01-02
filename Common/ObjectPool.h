#ifndef OBJECTPOOL_H
#define OBJECTPOOL_H

#include <QDebug>
#include <QHash>


// 对象池
class ObjectPool
{
public:
    // 静态对象
    static ObjectPool *Instance();
    // 插入对象
    void insertObject(QString key, QObject* obj);
    // 获取对象
    QObject* getObject(QString key);
    // 打印所有对象
    void showObjects();
    
private:
    ObjectPool();
    QHash<QString, QObject*> m_objects;
    static ObjectPool *m_instance;
    
    /*
    ObjectPool *object = ObjectPool::Instance();
    object->insertObject("ObjectPool", this);
    */
    
};

#endif // OBJECTPOOL_H
