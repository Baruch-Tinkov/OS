#ifndef TSQUEUE_H
#define TSQUEUE_H

#include <pthread.h>
#include "QueueNode.h"

/* Thread-safe queue. 
*/
typedef struct TSQueue {
    int m_size;
    /*  m_dummy->m_next always points to the first node in the queue.
        m_dummy->m_previous always points to the last node in the queue.
        Unless the queue is empty - in which case they both point to m_dummy itself. 
    */
    QueueNode* m_dummy; 
    pthread_mutex_t m_lock;
    pthread_cond_t m_condNotEmpty;
} TSQueue;

/*  @brief Make sure to call destroyQueue to avoid memory leaks. 
    @returns An empty TSQueue on success, NULL on failure.
*/
TSQueue* createQueue();

/*  @brief Does NOT free any internal data stored in the nodes.
    @param queue Pointer to TSQueue to destroy.
*/
void destroyQueue(TSQueue* queue);

/*  @param queue Pointer to TSQueue to enqueue into.
    @param data Pointer to data to enqueue.
    @returns A pointer to the enqueued node on success. NULL on failure.
*/
QueueNode* enqueue(TSQueue* queue, void* data);

/*  @param queue Pointer to TSQueue to dequeue from.
    @returns Pointer to data of the dequeued node on success, NULL if arguments are illegal.
*/
void* dequeue(TSQueue* queue);

/*  @brief Unlike dequeue which removes the head, reverseDequeue removes the tail.
    @param queue Pointer to TSQueue to dequeue from.
    @returns Pointer to data of the dequeued node on success, NULL if arguments are illegal.
*/
void* reverseDequeue(TSQueue* queue);

/*  @brief Removes a node with a certain index.
    @param queue Pointer to TSQueue to dequeue from.
    @param index The index of the node to dequeue.
    @returns Pointer to data of the dequeued node on success, NULL if arguments are illegal.
*/
void* dequeueByIndex(TSQueue* queue, int index);

/*  @brief Used to efficiently remove a fulfilled request from the active queue.
    @param queue Pointer to the TSQueue to remove the node from.
    @param node Pointer to the QueueNode to remove. Will become NULL after this function finishes.
    @returns The data stored in node.
*/
void* removeNode(TSQueue* queue, QueueNode* node);

/*  @returns 1 if queue is empty, 0 otherwise. 
    @returns Returns a negative value on failure.
*/
int isQueEmpty(TSQueue* queue);

/*  @param queue Pointer to the TSQueue to query.
    @returns Returns a negative value on failure.
*/
int getQueSize(TSQueue* queue);

#endif // TSQUEUE_H