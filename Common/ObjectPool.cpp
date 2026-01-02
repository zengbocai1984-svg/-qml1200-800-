#include "ObjectPool.h"


ObjectPool *ObjectPool::m_instance = new ObjectPool;

ObjectPool::ObjectPool()
{}


ObjectPool *ObjectPool::Instance()
{
    return m_instance;
}

void ObjectPool::insertObject(QString key, QObject *obj)
{
    m_objects.insert(key, obj);
}

QObject *ObjectPool::getObject(QString key)
{
    QHashIterator <QString, QObject *> it(m_objects);
    while (it.hasNext())
    {
        if (it.next().key() == key)
        {
            return it.value();
        }
    }
    return nullptr;
}

void ObjectPool::showObjects()
{
    QHashIterator <QString, QObject *> it(m_objects);
    while (it.hasNext())
    {
        it.next();
        qDebug() << it.key() << it.value();
    }
}
