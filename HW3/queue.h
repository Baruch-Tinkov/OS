#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>
#include "queueNode.h"

/* Thread-safe queue. 
*/
typedef struct Queue {
    int m_size;
    /*  m_dummy->m_next always points to the first node in the queue.
        m_dummy->m_previous always points to the last node in the queue.
        Unless the queue is empty - in which case they both point to m_dummy itself. 
    */
    QueueNode* m_dummy; 
    pthread_mutex_t m_lock;
    pthread_cond_t m_condNotEmpty;
} Queue;

/*  @brief Make sure to call destroyQueue to avoid memory leaks. 
    @returns An empty Queue on success, NULL on failure.
*/
Queue* createQueue();

/*  @brief Does NOT free any internal data stored in the nodes.
    @param queue Pointer to Queue to destroy.
*/
void destroyQueue(Queue* queue);

/*  @param queue Pointer to Queue to enqueue into.
    @param data Pointer to data to enqueue.
    @returns 0 on success, 1 on failure.
*/
int enqueue(Queue* queue, void* data);

/*  @param queue Pointer to Queue to dequeue from.
    @returns Pointer to data of the dequeued node.
*/
void* dequeue(Queue* queue);

#endif // QUEUE_H