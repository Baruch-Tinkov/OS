#include "QueueManager.h"

QueueManager* createManager(int capacity) {
    QueueManager* manager = (QueueManager*)malloc(sizeof(QueueManager));
    if (!manager) {
        return NULL;
    }
    manager->m_regular = createQueue();
    if (!manager->m_regular) {
        free(manager);
        return NULL;
    }
    manager->m_vip = createQueue();
    if (!manager->m_vip) {
        destroyQueue(manager->m_regular);
        free(manager);
        return NULL;
    }
    manager->m_active = createQueue();
    if (!manager->m_active) {
        destroyQueue(manager->m_vip);
        destroyQueue(manager->m_regular);
        free(manager);
    }
    manager->m_capacity = capacity;
    manager->m_isVipThreadActive = 0;
    pthread_mutex_init(&manager->m_lock, NULL);
    pthread_cond_init(&manager->m_condCanHandleRegular, NULL);
    pthread_cond_init(&manager->m_condCanHandleVip, NULL);
    pthread_cond_init(&manager->m_condNotFull, NULL);

    return manager;
}


void destroyManager(QueueManager* manager) {
    if (!manager) {
        return;
    }
    destroyQueue(manager->m_regular);
    destroyQueue(manager->m_vip);
    destroyQueue(manager->m_active);
}


int managerIsFull(QueueManager* manager) {
    if (!manager) {
        return -1;
    }

    return (manager->m_regular->m_size + 
            manager->m_active->m_size +
            manager->m_vip->m_size +
            manager->m_isVipThreadActive) == manager->m_capacity;
}


QueueNode* enqueueRequest(QueueManager* manager, void* data) {
    if (!manager || !data) {
        return NULL;
    }

    Request* 
    TSQueue* targetQueue = (isVip) ? manager->m_vip : manager->m_regular;
    pthread_mutex_lock(&manager->m_lock);
    while (managerIsFull(manager)) {
        pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
    }
    QueueNode* newNode = enqueue(targetQueue, data);
    if (!newNode) {
        pthread_mutex_unlock(&manager->m_lock);
        return NULL;
    }
    
    if (isEmpty(manager->m_vip)) {
        pthread_cond_signal(&manager->m_condCanHandleRegular);
    } else {
        pthread_cond_signal(&manager->m_condCanHandleVip);
    }
    pthread_mutex_unlock(&manager->m_lock);

    return newNode;
}


QueueNode* regularDequeueRequest(QueueManager* manager) {
    if (!manager) {
        return NULL;
    }

    pthread_mutex_lock(&manager->m_lock);
    while (!isEmpty(manager->m_vip) || isEmpty(manager->m_regular)) {
        pthread_cond_wait(&manager->m_condCanHandleRegular, &manager->m_lock);
    }

    void* data = dequeue(manager->m_regular);
    QueueNode* enqueuedNode = enqueue(manager->m_active, data);
    if (!enqueuedNode) {
        pthread_mutex_unlock(&manager->m_lock);
        return NULL;
    }
    pthread_mutex_unlock(&manager->m_lock);

    // Useful pointer if we want to efficiently remove this node from the queue in the future.
    return enqueuedNode;
}

void* vipDequeueRequest(QueueManager* manager) {
    if (!manager) {
        return NULL;
    }

    pthread_mutex_lock(&manager->m_lock);
    while (isEmpty(manager->m_vip)) {
        pthread_cond_wait(&manager->m_condCanHandleVip, &manager->m_lock);
    }
    void* data = dequeue(manager->m_vip);
    manager->m_isVipThreadActive = 1;
    pthread_mutex_unlock(&manager->m_lock);

    return data;
}


int sendRegularSignal(QueueManager* manager) {
    if (!manager) {
        return 1;
    }
    pthread_mutex_lock(&manager->m_lock);
    pthread_cond_signal(&manager->m_condCanHandleRegular);
    pthread_mutex_unlock(&manager->m_lock);
    return 0;
}


int sendVipSignal(QueueManager* manager) {
    if (!manager) {
        return 1;
    }
    pthread_mutex_lock(&manager->m_lock);
    pthread_cond_signal(&manager->m_condCanHandleVip);
    pthread_mutex_unlock(&manager->m_lock);
    return 0;
}


int sendNotFullSignal(QueueManager* manager) {
    if (!manager) {
        return 1;
    }
    pthread_mutex_lock(&manager->m_lock);
    pthread_cond_signal(&manager->m_condNotFull);
    pthread_mutex_unlock(&manager->m_lock);
    return 0;
}