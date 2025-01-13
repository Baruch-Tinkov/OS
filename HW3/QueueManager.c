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

    manager->m_activeCount = 0;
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
    pthread_mutex_destroy(&manager->m_lock);
    pthread_cond_destroy(&manager->m_condCanHandleRegular);
    pthread_cond_destroy(&manager->m_condCanHandleVip);
    pthread_cond_destroy(&manager->m_condNotFull);
    pthread_cond_destroy(&manager->m_condEmpty);
}


int managerIsFull(QueueManager* manager) {
    if (!manager) {
        return -1;
    }

    return (getQueSize(manager->m_regular) + 
            manager->m_activeCount +
            getQueSize(manager->m_vip) +
            manager->m_isVipThreadActive) == manager->m_capacity;
}


int managerIsEmpty(QueueManager* manager) {
    if (!manager) {
        return -1;
    }

    return (getQueSize(manager->m_regular) + 
            manager->m_activeCount +
            getQueSize(manager->m_vip) +
            manager->m_isVipThreadActive) == 0;
}


QueueManager* enqueueRequest(QueueManager* manager, void* data) {
    if (!manager || !data) {
        return NULL;
    }

    Request* request = (Request*)data;
    Queue* targetQueue = (request->isVip) ? manager->m_vip : manager->m_regular;

    pthread_mutex_lock(&manager->m_lock);

    manager->attemptingToEnqueue = 1;

    if (managerIsFull(manager)) {
        // Block policy
        if (!strcasecmp(manager->m_schedalg, "block")) {
            while (managerIsFull(manager)) {    // Block while the manager is full
                pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
            }
        }
        // Drop-Head policy
        else if (!strcasecmp(manager->m_schedalg, "dh")) {
            if (!isQueEmpty(manager->m_regular)) { // If regular queue is NOT empty, drop the head
                Request* requestToRemove = (Request*)dequeueHead(manager->m_regular);
                Close(requestToRemove->connfd);
                free(requestToRemove);
            } else {                            // Otherwise, if the regular queue is empty - block
                while (managerIsFull(manager)) {
                    pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
                }
            }
        }
        // Drop-Tail policy
        else if (!strcasecmp(manager->m_schedalg, "dt")) {

            // I DON'T KNOW IF THIS IS THE CORRECT LOGIC FOR DROP-TAIL - WAIT FOR THE TA TO CONFIRM
            if (request->isVip) {
                if (!isQueEmpty(manager->m_regular)) {
                    Request* requestToRemove = (Request*)dequeueTail(manager->m_regular);
                    Close(requestToRemove->connfd);
                    free(requestToRemove);
                } else {
                    while (managerIsFull(manager)) {
                        pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
                    }
                }
            } else {
                Close(request->connfd);
                free(request);
                manager->attemptingToEnqueue = 0;
                pthread_mutex_unlock(&manager->m_lock);
                return manager;
            }
            
            // THIS IS THE PREVIOUS IMPLEMENTATION OF DROP-TAIL

        /*
            if (!isQueEmpty(manager->m_regular)) { // If regular queue is NOT empty:
                if (request->isVip) {           // And (1) current request is VIP, drop the tail
                    Request* requestToRemove = (Request*)dequeueTail(manager->m_regular);
                    Close(requestToRemove->connfd);
                    free(requestToRemove);
                } else {                        // Or (2) current request is regular, drop the request
                    Close(request->connfd);
                    free(request);
                    manager->attemptingToEnqueue = 0;
                    pthread_mutex_unlock(&manager->m_lock);
                    return manager;
                }
            } else {                            // Otherwise, if the regular queue is empty - block
                while (managerIsFull(manager)) {
                    pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
                }
            }
        */
        }
        // Block-Flush policy
        else if (!strcasecmp(manager->m_schedalg, "bf")) {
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
        // Drop Random policy
        else if (!strcasecmp(manager->m_schedalg, "random")) {
            if (!isQueEmpty(manager->m_regular)) {
                int numToDrop = (int)((getQueSize(manager->m_regular) + 1) / 2);
                for (int i = 0 ; i < numToDrop ; i++) {
                    int indexToRemove = (rand() % getQueSize(manager->m_regular));
                    Request* request = (Request*)dequeueAtIndex(manager->m_regular, indexToRemove);
                    Close(request->connfd);
                    free(request);
                }
            } else {
                while (managerIsFull(manager)) {
                    pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
                }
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


void* regularDequeueRequest(QueueManager* manager) {
    if (!manager) {
        return NULL;
    }

    pthread_mutex_lock(&manager->m_lock);

    while (!isQueEmpty(manager->m_vip) || manager->m_isVipThreadActive || isQueEmpty(manager->m_regular)) {
        pthread_cond_wait(&manager->m_condCanHandleRegular, &manager->m_lock);
    }
    void* data = dequeueHead(manager->m_regular);
    (manager->m_activeCount)++;

    pthread_mutex_unlock(&manager->m_lock);

    return data;
}


void* vipDequeueRequest(QueueManager* manager) {
    if (!manager) {
        return NULL;
    }

    pthread_mutex_lock(&manager->m_lock);

    while (isQueEmpty(manager->m_vip)) {
        pthread_cond_wait(&manager->m_condCanHandleVip, &manager->m_lock);  // logically, only the main thread can wake the VIP thread up
    }
    void* data = dequeueHead(manager->m_vip);
    manager->m_isVipThreadActive = 1;   // remember to set it back to 0 after the thread finishes handling the request.

    pthread_mutex_unlock(&manager->m_lock);

    return data;
}


void handleSignalsForThread(QueueManager* manager, int isVipThread) {
    if (!manager) {
        return;
    }

    pthread_mutex_lock(&manager->m_lock);
    
    if (isVipThread) {
        manager->m_isVipThreadActive = 0;
    } else {
        (manager->m_activeCount)--;
    }
    
    if (manager->attemptingToEnqueue) {
        if (managerIsEmpty(manager) && !strcasecmp(manager->m_schedalg, "bf")) {
            pthread_cond_signal(&manager->m_condEmpty);
        } else {
            pthread_cond_signal(&manager->m_condNotFull);
        }
    }
    else if (isQueEmpty(manager->m_vip) && (!manager->m_isVipThreadActive) && (!isQueEmpty(manager->m_regular))) {
        pthread_cond_signal(&manager->m_condCanHandleRegular);
    }
    
    pthread_mutex_unlock(&manager->m_lock);
}
