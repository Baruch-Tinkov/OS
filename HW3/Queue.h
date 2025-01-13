#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>
#include "QueueNode.h"

typedef struct Queue {
    int m_size;
    /*  m_dummy->m_next always points to the first node in the queue.
        m_dummy->m_previous always points to the last node in the queue.
        Unless the queue is empty - in which case they both point to m_dummy itself. 
    */
    QueueNode* m_dummy; 
} Queue;

/**
 * @brief Creates a new Queue.
 * Make sure to call destroyQueue to avoid memory leaks.
 * @return An empty Queue on success, NULL on failure.
 */
Queue* createQueue();

/**
 * @brief Destroys the Queue.
 * Does NOT free any internal data stored in the nodes.
 * @param queue Pointer to Queue to destroy.
 */
void destroyQueue(Queue* queue);

/**
 * @brief Enqueues data into the Queue.
 * @param queue Pointer to Queue to enqueue into.
 * @param data Pointer to data to enqueue.
 * @return A pointer to the enqueued node on success, NULL on failure.
 */
QueueNode* enqueue(Queue* queue, void* data);

/**
 * @brief Dequeues the head of the Queue.
 * @param queue Pointer to Queue to dequeue head from.
 * @return Pointer to data of the dequeued node on success, NULL if arguments are illegal.
 */
void* dequeueHead(Queue* queue);

/**
 * @brief Dequeues the tail of the Queue.
 * @param queue Pointer to Queue to dequeue tail from.
 * @return Pointer to data of the dequeued node on success, NULL if arguments are illegal.
 */
void* dequeueTail(Queue* queue);

/**
 * @brief Removes a node with a certain index.
 * @param queue Pointer to Queue to dequeue from.
 * @param index The index of the node to dequeue.
 * @return Pointer to data of the dequeued node on success, NULL if arguments are illegal.
 */
void* dequeueAtIndex(Queue* queue, int index);

/**
 * @brief Checks if the Queue is empty.
 * @param queue Pointer to the Queue to query.
 * @return 1 if queue is empty, 0 otherwise. Returns a negative value on failure.
 */
int isQueEmpty(Queue* queue);

/**
 * @brief Gets the size of the Queue.
 * @param queue Pointer to the Queue to query.
 * @return The size of the Queue. Returns a negative value on failure.
 */
int getQueSize(Queue* queue);

#endif // QUEUE_H
