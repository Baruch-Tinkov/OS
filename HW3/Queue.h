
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
    @returns A pointer to the enqueued node on success. NULL on failure.
*/
QueueNode* enqueue(Queue* queue, void* data);

/*  @param queue Pointer to Queue to dequeue from.
    @returns Pointer to data of the dequeued node on success, NULL if arguments are illegal.
*/
void* dequeue(Queue* queue);

/*  @brief Unlike dequeue which removes the head, reverseDequeue removes the tail.
    @param queue Pointer to Queue to dequeue from.
    @returns Pointer to data of the dequeued node on success, NULL if arguments are illegal.
*/
void* reverseDequeue(Queue* queue);

/*  @brief Removes a node with a certain index.
    @param queue Pointer to Queue to dequeue from.
    @param index The index of the node to dequeue.
    @returns Pointer to data of the dequeued node on success, NULL if arguments are illegal.
*/
void* dequeueByIndex(Queue* queue, int index);

/*  @brief Used to efficiently remove a fulfilled request from the active queue.
    @param queue Pointer to the Queue to remove the node from.
    @param node Pointer to the QueueNode to remove. Will become NULL after this function finishes.
    @returns The data stored in node.
*/
void* removeNode(Queue* queue, QueueNode* node);

/*  @returns 1 if queue is empty, 0 otherwise. 
    @returns Returns a negative value on failure.
*/
int isQueEmpty(Queue* queue);

/*  @param queue Pointer to the Queue to query.
    @returns Returns a negative value on failure.
*/
int getQueSize(Queue* queue);


#endif // QUEUE_H
