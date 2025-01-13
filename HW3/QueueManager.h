#ifndef QUEUEMANAGER_H
#define QUEUEMANAGER_H

#include "Queue.h"
#include "serverStructs.h"
#include "segel.h"


/*  Handles enqueuing and dequeuing requests.
*/
typedef struct QueueManager {
    int m_capacity;             // The total number of requests that can be managed at any time (enqueued + processed).
    char* m_schedalg;           // Overloading policy of the manager (block, dh, dt, bf, random)
    Queue* m_regular;           // Queue of regular requests awaiting to be processed. 
    int m_activeCount;          // Number of regular requests being processed.
    Queue* m_vip;               // Queue of VIP requests awaiting to be processed. 
    int m_isVipThreadActive;    // Holds 1 if the VIP thread is processing a request, 0 otherwise.
    int attemptingToEnqueue;    // Holds 1 if the main thread is attempting to enqueue a request. 
    pthread_mutex_t m_lock;
    pthread_cond_t m_condCanHandleRegular;
    pthread_cond_t m_condCanHandleVip;
    pthread_cond_t m_condNotFull;
    pthread_cond_t m_condEmpty;

} QueueManager;

/**
 * @brief Creates a new QueueManager.
 * @param capacity How many requests this manager is allowed to manage at any given time (buffered + active).
 * @param schedalg The overloading policy of the manager (block, dh, dt, bf, random).
 * @return Pointer to a new QueueManager on success, NULL on failure.
 */
QueueManager* createManager(int capacity, char* schedalg);

/**
 * @brief Destroys the QueueManager.
 * Does NOT destroy any internal data stored in the queues.
 * @param manager Pointer to QueueManager to destroy.
 */
void destroyManager(QueueManager* manager);

/**
 * @brief Checks if the manager is full.
 * @param manager Pointer to the QueueManager to query.
 * @return 1 if manager is full, 0 otherwise. Returns a negative integer on failure.
 */
int managerIsFull(QueueManager* manager);

/**
 * @brief Enqueues a request into the manager's queues.
 * @param manager Pointer to the QueueManager.
 * @param data Pointer to the request to enqueue.
 * @param schedalg The overloading policy.
 * @return Pointer to the manager on success, NULL on failure.
 */
QueueManager* enqueueRequest(QueueManager* manager, void* data);

/**
 * @brief Dequeues a regular request.
 * Used by threads that handle regular requests only.
 * @param manager Pointer to the QueueManager.
 * @return The data of the dequeued request on success, NULL on illegal arguments.
 */
void* regularDequeueRequest(QueueManager* manager);

/**
 * @brief Dequeues a VIP request.
 * Used by the thread that handles VIP requests only.
 * @param manager Pointer to the QueueManager.
 * @return The data of the dequeued request on success, NULL on illegal arguments.
 */
void* vipDequeueRequest(QueueManager* manager);

/**
 * @brief Checks if the manager is empty.
 * @param manager Pointer to the QueueManager to query.
 * @return 1 if manager is empty, 0 otherwise. Returns a negative integer on illegal arguments.
 */
int managerIsEmpty(QueueManager* manager);

/**
 * @brief Handles sending the correct signals for both VIP and regular threads.
 * Do not use in any function defined in the QueueManager.h header as it might cause a deadlock.
 * @param manager Pointer to the QueueManager to handle signals for.
 * @param isVipThread 1 if the thread is a VIP thread, 0 otherwise.
 */
void handleSignalsForThread(QueueManager* manager, int isVipThread);


#endif // QUEUEMANAGER_H