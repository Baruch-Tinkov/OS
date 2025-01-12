#include "TSQueue.h"


TSQueue* createQueue() {
    TSQueue* newQueue = (TSQueue*)malloc(sizeof(TSQueue));
    if (!newQueue) {
        return NULL;
    }
    QueueNode* dummy = createNode();
    if (!dummy) {
        free(newQueue);
        return NULL;
    }

    newQueue->m_dummy = dummy;
    newQueue->m_size = 0;
    pthread_mutex_init(&newQueue->m_lock, NULL);
    pthread_cond_init(&newQueue->m_condNotEmpty, NULL);

    return newQueue;
}


void destroyQueue(TSQueue* queue) {
    if (!queue) {
        return;
    }

    QueueNode* next = queue->m_dummy->m_next;
    while (next != queue->m_dummy) {
        QueueNode* toDestroy = next;
        next = next->m_next;
        destroyNode(toDestroy);
    }
    destroyNode(queue->m_dummy);
    pthread_mutex_destroy(&queue->m_lock);
    pthread_cond_destroy(&queue->m_condNotEmpty);
    free(queue);
}


QueueNode* enqueue(TSQueue* queue, void* data) {
    if (!queue || !data) {
        return NULL;
    }

    QueueNode* dummy = queue->m_dummy;

    pthread_mutex_lock(&queue->m_lock);
    QueueNode* newNode = createNode();
    if (!newNode) {
        pthread_mutex_unlock(&queue->m_lock);
        return NULL;
    }
    newNode->m_data = data;

    dummy->m_previous->m_next = newNode;
    newNode->m_previous = dummy->m_previous;
    newNode->m_next = dummy;
    dummy->m_previous = newNode;
    queue->m_size++;
    pthread_cond_signal(&queue->m_condNotEmpty);
    pthread_mutex_unlock(&queue->m_lock);

    return newNode;
}


void* dequeue(TSQueue* queue) {
    if (!queue) {
        return NULL;
    }

    QueueNode* dummy = queue->m_dummy;

    pthread_mutex_lock(&queue->m_lock);
    while (queue->m_size == 0) {
        pthread_cond_wait(&queue->m_condNotEmpty, &queue->m_lock);
    }

    QueueNode* toDestroy = dummy->m_next;
    void* dataToReturn = toDestroy->m_data;
    toDestroy->m_previous->m_next = toDestroy->m_next;
    toDestroy->m_next->m_previous = toDestroy->m_previous;
    destroyNode(toDestroy);
    queue->m_size--;
    pthread_mutex_unlock(&queue->m_lock);

    return dataToReturn;
}


void* reverseDequeue(TSQueue* queue) {
    if (!queue) {
        return NULL;
    }

    QueueNode* dummy = queue->m_dummy;

    pthread_mutex_lock(&queue->m_lock);
    while (queue->m_size == 0) {
        pthread_cond_wait(&queue->m_condNotEmpty, &queue->m_lock);
    }

    QueueNode* toDestroy = dummy->m_previous;
    void* dataToReturn = toDestroy->m_data;
    toDestroy->m_previous->m_next = toDestroy->m_next;
    toDestroy->m_next->m_previous = toDestroy->m_previous;
    destroyNode(toDestroy);
    queue->m_size--;
    pthread_mutex_unlock(&queue->m_lock);

    return dataToReturn;
}


void* removeNode(TSQueue* queue, QueueNode* node) {
    if (!queue || !node) {
        return NULL;
    }
    QueueNode* dummy = queue->m_dummy;
    if (node == dummy) {
        return NULL;
    }

    pthread_mutex_lock(&queue->m_lock);
    void* dataToReturn = node->m_data;
    node->m_previous->m_next = node->m_next;
    node->m_next->m_previous = node->m_previous;
    destroyNode(node);
    node = NULL;
    queue->m_size--;
    pthread_mutex_unlock(&queue->m_lock);

    return dataToReturn;
}


int isEmpty(TSQueue* queue) {
    if (!queue) {
        return -1;
    }

    pthread_mutex_lock(&queue->m_lock);
    int empty = !(queue->m_size);
    pthread_mutex_unlock(&queue->m_lock);

    return empty;
}