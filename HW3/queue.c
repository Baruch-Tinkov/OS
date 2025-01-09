#include "queue.h"


Queue* createQueue() {
    Queue* newQueue = (Queue*)malloc(sizeof(Queue));
    QueueNode* dummy = createNode();
    if (!newQueue || !dummy) {
        return NULL;
    }

    newQueue->m_dummy = dummy;
    newQueue->m_size = 0;
    pthread_mutex_init(&newQueue->m_lock, NULL);
    pthread_cond_init(&newQueue->m_condNotEmpty, NULL);

    return newQueue;
}


void destroyQueue(Queue* queue) {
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


int enqueue(Queue* queue, void* data) {
    if (!queue || !data) {
        return 1;
    }

    pthread_mutex_lock(&queue->m_lock);
    QueueNode* newNode = createNode();
    if (!newNode) {
        pthread_mutex_unlock(&queue->m_lock);
        return 1;
    }

    newNode->m_data = data;
    QueueNode* dummy = queue->m_dummy;

    dummy->m_previous->m_next = newNode;
    newNode->m_previous = dummy->m_previous;
    newNode->m_next = dummy;
    dummy->m_previous = newNode;
    queue->m_size++;

    pthread_cond_signal(&queue->m_condNotEmpty);
    pthread_mutex_unlock(&queue->m_lock);
    return 0;
}


void* dequeue(Queue* queue) {
    if (!queue || queue->m_dummy->m_next == queue->m_dummy) {
        return NULL;
    }

    pthread_mutex_lock(&queue->m_lock);
    while (queue->m_size == 0) {
        pthread_cond_wait(&queue->m_condNotEmpty, &queue->m_lock);
    }
    QueueNode* dummy = queue->m_dummy;
    QueueNode* toDestroy = dummy->m_next;
    void* dataToReturn = toDestroy->m_data;

    toDestroy->m_previous->m_next = toDestroy->m_next;
    toDestroy->m_next->m_previous = toDestroy->m_previous;
    destroyNode(toDestroy);
    queue->m_size--;

    pthread_mutex_unlock(&queue->m_lock);
    return dataToReturn;
}