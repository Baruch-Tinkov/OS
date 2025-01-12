
#include "Queue.h"

Queue* createQueue() {
    Queue* newQueue = (Queue*)malloc(sizeof(Queue));
    if (!newQueue) {
        fprintf(stderr, "malloc failed in createQueue().\n");
        return NULL;
    }
    QueueNode* dummy = createNode();
    if (!dummy) {
        fprintf(stderr, "malloc failed in createQueue().\n");
        free(newQueue);
        return NULL;
    }

    newQueue->m_dummy = dummy;
    newQueue->m_size = 0;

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
    free(queue);
}


QueueNode* enqueue(Queue* queue, void* data) {
    if (!queue || !data) {
        return NULL;
    }

    QueueNode* dummy = queue->m_dummy;
    QueueNode* newNode = createNode();
    if (!newNode) {
        fprintf(stderr, "createNode() failed.\n");
        return NULL;
    }
    newNode->m_data = data;

    dummy->m_previous->m_next = newNode;
    newNode->m_previous = dummy->m_previous;
    newNode->m_next = dummy;
    dummy->m_previous = newNode;
    queue->m_size++;

    return newNode;
}


void* dequeue(Queue* queue) {
    if (isQueEmpty(queue)) {
        return NULL;
    }

    QueueNode* dummy = queue->m_dummy;

    QueueNode* toDestroy = dummy->m_next;
    void* dataToReturn = toDestroy->m_data;
    toDestroy->m_previous->m_next = toDestroy->m_next;
    toDestroy->m_next->m_previous = toDestroy->m_previous;
    destroyNode(toDestroy);
    queue->m_size--;

    return dataToReturn;
}


void* reverseDequeue(Queue* queue) {
    if (isQueEmpty(queue)) {
        return NULL;
    }

    QueueNode* dummy = queue->m_dummy;
    
    QueueNode* toDestroy = dummy->m_previous;
    void* dataToReturn = toDestroy->m_data;
    toDestroy->m_previous->m_next = toDestroy->m_next;
    toDestroy->m_next->m_previous = toDestroy->m_previous;
    destroyNode(toDestroy);
    queue->m_size--;

    return dataToReturn;
}

void* dequeueByIndex(Queue* queue, int index) {
    if (!queue || index < 0 || index >= queue->m_size) {
        return NULL;
    }

    QueueNode* toRemove = queue->m_dummy->m_next;
    for (int i = 1 ; i < index ; i++) {
        toRemove = toRemove->m_next;
    }
    void* dataToReturn = toRemove->m_data;
    toRemove->m_previous->m_next = toRemove->m_next;
    toRemove->m_next->m_previous = toRemove->m_previous;
    destroyNode(toRemove);
    queue->m_size--;

    return dataToReturn;
}


void* removeNode(Queue* queue, QueueNode* node) {
    if (!queue || !node) {
        return NULL;
    }
    QueueNode* dummy = queue->m_dummy;
    if (node == dummy) {
        return NULL;
    }

    void* dataToReturn = node->m_data;

    node->m_previous->m_next = node->m_next;
    node->m_next->m_previous = node->m_previous;
    destroyNode(node);
    node = NULL;
    queue->m_size--;

    return dataToReturn;
}


int isQueEmpty(Queue* queue) {
    if (!queue) {
        return -1;
    }

    return !(queue->m_size);
}


int getQueSize(Queue* queue) {
    if (!queue) {
        return -1;
    }

    return queue->m_size;
}
