#ifndef QUEUEMANAGER_H
#define QUEUEMANAGER_H

#include "TSQueue.h"
#include "serverStructs.h"
#include "segel.h"


/*  Handles enqueuing and dequeuing requests.
*/
typedef struct QueueManager {
    int m_capacity;             // The total number of requests that can be managed at any time (enqueued + processed).
    char* m_schedalg;           // Overloading policy of the manager (block, dh, dt, bf, random)
    TSQueue* m_regular;         // Queue of regular requests awaiting to be processed. 
    TSQueue* m_active;          // Queue of regular requests currently being processed. (can probably be replaced with a simply counter)
    TSQueue* m_vip;             // Queue of VIP requests awaiting to be processed. 
    int m_isVipThreadActive;    // Holds 1 if the VIP thread is processing a request, 0 otherwise.
    int attemptingToEnqueue;    // Holds 1 if the main thread is attempting to enqueue a request. 
    pthread_mutex_t m_lock;
    pthread_cond_t m_condCanHandleRegular;
    pthread_cond_t m_condCanHandleVip;
    pthread_cond_t m_condNotFull;
    pthread_cond_t m_condEmpty;

} QueueManager;

/*  @param capacity How many requests this manager is allowed to manage at any given time (buffered + active).
    @returns Pointer to a new QueueManager on success, NULL on failure.
*/
QueueManager* createManager(int capacity, char* schedalg);

/*  @brief Does NOT destroy any internal data stored in the queues.
    @param manager Pointer to QueueManager to destroy.
*/
void destroyManager(QueueManager* manager);

/*  @param manager Pointer to the QueueManager to query.
    @returns 1 if manager is full, 0 otherwise.
    Returns a negative integer on failure.
*/
int managerIsFull(QueueManager* manager);

/*  @brief If the manager is at capacity, it will wait for an m_condNotFull signal
    before it can resume enqueuing requests.
    @param data Pointer to the request to enqueue.
    @param schedalg The overloading policy.
    @returns Pointer to the manager on success, NULL on failure.
*/
QueueManager* enqueueRequest(QueueManager* manager, void* data);

/*  @brief Used by threads that handle regular requests only.
    Reminder: Send an m_condNotFull signal after a worker thread finishes handling the request.
    @returns A pointer to the node enqueued into the m_active queue on success (queue of actively processed requests), 
    NULL on failure.
*/
QueueNode* regularDequeueRequest(QueueManager* manager);

/*  @brief Used by the thread that handles VIP requests only.
    Reminder 1: Send an m_condNotFull signal after the worker thread finishes handling the request.
    Reminder 2: Send an m_condCanHandleRegular signal if the m_vip queue is empty after the worker thread finishes handling the request.
    @returns The data of the dequeued request on success, NULL on failure.
*/
void* vipDequeueRequest(QueueManager* manager);

/*  @brief Handles sending the correct signals for the VIP thread after it finished handling a request.
    Do not use in any function defined in the QueueManager.h header as it might cause a deadlock.
*/
void handleSignalsForVip(QueueManager* manager);

/*  @brief Handles sending the correct signals for a regular thread after it finished handling a request.
    Do not use in any function defined in the QueueManager.h header as it might cause a deadlock.
    @param node Pointer to a QueueNode to remove - the same one received after using regularDequeueRequest.
*/
void handleSignalsForRegular(QueueManager* manager, QueueNode* node);


#endif // QUEUEMANAGER_H