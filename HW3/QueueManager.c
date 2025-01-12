#include "QueueManager.h"


QueueManager* createManager(int capacity, char* schedalg) {
    QueueManager* manager = (QueueManager*)malloc(sizeof(QueueManager));
    if (!manager || !schedalg) {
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
    manager->m_schedalg = schedalg;
    manager->m_isVipThreadActive = 0;
    pthread_mutex_init(&manager->m_lock, NULL);
    pthread_cond_init(&manager->m_condCanHandleRegular, NULL);
    pthread_cond_init(&manager->m_condCanHandleVip, NULL);
    pthread_cond_init(&manager->m_condNotFull, NULL);
    pthread_cond_init(&manager->m_condEmpty, NULL);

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

    return (getQueSize(manager->m_regular) + 
            getQueSize(manager->m_active) +
            getQueSize(manager->m_vip) +
            manager->m_isVipThreadActive) == manager->m_capacity;
}


int managerIsEmpty(QueueManager* manager) {
    if (!manager) {
        return -1;
    }

    return (getQueSize(manager->m_regular) + 
            getQueSize(manager->m_active) +
            getQueSize(manager->m_vip) +
            manager->m_isVipThreadActive) == 0;
}


QueueManager* enqueueRequest(QueueManager* manager, void* data) {
    if (!manager || !data) {
        return NULL;
    }

    Request* request = (Request*)data;
    TSQueue* targetQueue = (request->isVip) ? manager->m_vip : manager->m_regular;

    pthread_mutex_lock(&manager->m_lock);

    manager->attemptingToEnqueue = 1;

    if (!strcasecmp(manager->m_schedalg, "block")) {   // Block
        while (managerIsFull(manager)) {    // Block while the manager is full
            pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
        }
    }
    else if (!strcasecmp(manager->m_schedalg, "dh") && managerIsFull(manager)) {   // Drop Head
        if (!isQueEmpty(manager->m_regular)) { // If regular queue is NOT empty, drop the head
            Request* requestToRemove = (Request*)dequeue(manager->m_regular);
            Close(requestToRemove->connfd);
            free(requestToRemove);
        } else {                            // Otherwise, if the regular queue is empty - block
            while (managerIsFull(manager)) {
                pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
            }
        }
    }
    else if (!strcasecmp(manager->m_schedalg, "dt") && managerIsFull(manager)) {   // Drop Tail
        if (!isQueEmpty(manager->m_regular)) { // If regular queue is NOT empty:
            if (request->isVip) {           // And (1) current request is VIP, drop the tail
                Request* requestToRemove = (Request*)reverseDequeue(manager->m_regular);
                Close(requestToRemove->connfd);
                free(requestToRemove);
            } else {                        // Or (2) current request is regular, drop the request
                Close(request->connfd);
                free(request);
            }
        } else {                            // Otherwise, if the regular queue is empty - block
            while (managerIsFull(manager)) {
                pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
            }
        }
    }
    else if (!strcasecmp(manager->m_schedalg, "bf") && managerIsFull(manager)) {   // Block Flush
        while (!managerIsEmpty(manager)) {  // Block until the manager is empty
            pthread_cond_wait(&manager->m_condEmpty, &manager->m_lock); 
        }   
        if (!request->isVip) {              // Once the manager is empty, drop the current request ONLY if it's NOT a VIP request
            Close(request->connfd);
            free(request);
            manager->attemptingToEnqueue = 0;
            pthread_mutex_unlock(&manager->m_lock);
            return manager;
        }
    }
    else if (!strcasecmp(manager->m_schedalg, "random") && managerIsFull(manager)) {   // Drop Random
        if (!isQueEmpty(manager->m_regular)) {
            int numToDrop = (int)((getQueSize(manager->m_regular) + 1) / 2);
            for (int i = 0 ; i < numToDrop ; i++) {
                int indexToRemove = rand() % getQueSize(manager->m_regular);
                Request* request =  (Request*)dequeueByIndex(manager->m_regular, indexToRemove);
                Close(request->connfd);
                free(request);
            }
        }
    }

    manager->attemptingToEnqueue = 0;

    QueueNode* newNode = enqueue(targetQueue, data);
    if (!newNode) {
        pthread_mutex_unlock(&manager->m_lock);
        fprintf(stderr, "enqueue failed.\n");
        return NULL;
    }
    if (isQueEmpty(manager->m_vip) && !manager->m_isVipThreadActive) {
        pthread_cond_signal(&manager->m_condCanHandleRegular);
    } else {
        pthread_cond_signal(&manager->m_condCanHandleVip);
    }
    pthread_mutex_unlock(&manager->m_lock);

    return manager;
}


QueueNode* regularDequeueRequest(QueueManager* manager) {
    if (!manager) {
        return NULL;
    }

    pthread_mutex_lock(&manager->m_lock);
    while (!isQueEmpty(manager->m_vip) || manager->m_isVipThreadActive || isQueEmpty(manager->m_regular)) {
        pthread_cond_wait(&manager->m_condCanHandleRegular, &manager->m_lock);
    }

    void* data = dequeue(manager->m_regular);
    QueueNode* enqueuedNode = enqueue(manager->m_active, data);
    if (!enqueuedNode) {
        pthread_mutex_unlock(&manager->m_lock);
        return NULL;
    }
    pthread_mutex_unlock(&manager->m_lock);

    // Useful pointer if we want to efficiently remove this node from the queue in the future using removeNode().
    return enqueuedNode;
}


void* vipDequeueRequest(QueueManager* manager) {
    if (!manager) {
        return NULL;
    }

    pthread_mutex_lock(&manager->m_lock);
    while (isQueEmpty(manager->m_vip)) {
        pthread_cond_wait(&manager->m_condCanHandleVip, &manager->m_lock);  // logically, only the main thread can wake the VIP thread up
    }
    void* data = dequeue(manager->m_vip);
    manager->m_isVipThreadActive = 1;   // remember to set it back to 0 after the thread finishes handling the request.
    pthread_mutex_unlock(&manager->m_lock);

    return data;
}


void handleSignalsForVip(QueueManager* manager) {
    if (!manager) {
        return;
    }

    pthread_mutex_lock(&manager->m_lock);
    manager->m_isVipThreadActive = 0;
    if (manager->attemptingToEnqueue) {                                         //  If the manager is attempting to enqueue
        if (!strcasecmp(manager->m_schedalg, "bf")) {                           //  (1) using the Block Flush policy 
            if (managerIsEmpty(manager)) {                                      //      (1.1)   and the manager is empty (no requests remaining to handle),
                pthread_cond_signal(&manager->m_condEmpty);                     //          allow the manager to resume.
            } 
            else if (isQueEmpty(manager->m_vip) && !isQueEmpty(manager->m_regular)) { //      (1.2)  and there are only regular requests enqueued,
                pthread_cond_signal(&manager->m_condCanHandleRegular);          //          wake up a regular worker thread.
            }
        } else {                                                                //  (2) NOT using the Block Flush policy 
            pthread_cond_signal(&manager->m_condNotFull);                       //      (2.1)   allow the manager to enqueue and handle sending the signals.
        }
    }                                                                           // If the manager is NOT attempting to enqueue
    else if (isQueEmpty(manager->m_vip) && !isQueEmpty(manager->m_regular)) {         // and there are no VIP requests enqueued,
        pthread_cond_signal(&manager->m_condCanHandleRegular);                  // wake up a regular worker thread.
    }
    pthread_mutex_unlock(&manager->m_lock);
}


void handleSignalsForRegular(QueueManager* manager, QueueNode* node) {
    if (!manager || !node) {
        return;
    }

    pthread_mutex_lock(&manager->m_lock);
    removeNode(manager->m_active, node);
    if (manager->attemptingToEnqueue) {                                         // If the manager is attempting to enqueue   
        if (!strcasecmp(manager->m_schedalg, "bf")) {                           //  (1) using the Block Flush policy 
            if (managerIsEmpty(manager)) {                                      //      (1.1)  and the manager is empty (no requests remaining to handle),
                pthread_cond_signal(&manager->m_condEmpty);                     //          allow the manager to resume.
            }                                                                   //      (1.2)  and the manager is NOT empty, but there are ONLY regular requests enqueued,
            else if (isQueEmpty(manager->m_vip) && !manager->m_isVipThreadActive && !isQueEmpty(manager->m_regular)) {
                pthread_cond_signal(&manager->m_condCanHandleRegular);          //          wake up a regular worker thread.
            }
        } else {                                                                //  (2) NOT using the Block Flush policy 
            pthread_cond_signal(&manager->m_condNotFull);                       //      (2.1)   allow the manager to enqueue and handle sending the signals.
        }
    }                                                                           // If the manager is NOT attempting to enqueue
    else if (isQueEmpty(manager->m_vip) && !manager->m_isVipThreadActive && !isQueEmpty(manager->m_regular)) {         // and there are no VIP requests enqueued,
        pthread_cond_signal(&manager->m_condCanHandleRegular);                  // wake up a regular worker thread.
    } 
    pthread_mutex_unlock(&manager->m_lock);
}
