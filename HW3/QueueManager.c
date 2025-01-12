#include "QueueManager.h"


QueueManager* createManager(int capacity) {
    QueueManager* manager = (QueueManager*)malloc(sizeof(QueueManager));
    if (!manager) {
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
    manager->m_isVipThreadActive = 0;
    pthread_mutex_init(&manager->m_lock, NULL);
    pthread_cond_init(&manager->m_condCanHandleRegular, NULL);
    pthread_cond_init(&manager->m_condCanHandleVip, NULL);
    pthread_cond_init(&manager->m_condNotFull, NULL);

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

    return (manager->m_regular->m_size + 
            manager->m_active->m_size +
            manager->m_vip->m_size +
            manager->m_isVipThreadActive) == manager->m_capacity;
}


void enqueueSendSignals(QueueManager* manager) {
    if (isEmpty(manager->m_vip) && !manager->m_isVipThreadActive) {
        pthread_cond_signal(&manager->m_condCanHandleRegular);
    } else {
        pthread_cond_signal(&manager->m_condCanHandleVip);
    }
}


QueueManager* enqueueRequest(QueueManager* manager, void* data, char* schedalg) {
    if (!manager || !data) {
        return NULL;
    }

    Request* request = (Request*)data;
    TSQueue* targetQueue = (request->isVip) ? manager->m_vip : manager->m_regular;

    pthread_mutex_lock(&manager->m_lock);
    manager->attemptingToEnqueue = 1;
    if (!strcasecmp(schedalg, "block")) {   // Block
        while (managerIsFull(manager)) {    // Block while the manager is full
            pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
        }
    }
    else if (!strcasecmp(schedalg, "dh") && managerIsFull(manager)) {   // Drop Head
        if (!isEmpty(manager->m_regular)) { // If regular queue is NOT empty, drop the head
            Request* requestToRemove = (Request*)dequeue(manager->m_regular);
            Close(requestToRemove->connfd);
            free(requestToRemove);
        } else {                            // Otherwise, if the regular queue is empty - block
            while (managerIsFull(manager)) {
                pthread_cond_wait(&manager->m_condNotFull, &manager->m_lock);
            }
        }
    }
    else if (!strcasecmp(schedalg, "dt") && managerIsFull(manager)) {   // Drop Tail
        if (!isEmpty(manager->m_regular)) { // If regular queue is NOT empty:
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
    else if (!strcasecmp(schedalg, "bf") && managerIsFull(manager)) {   // Block Flush

    }
    else if (!strcasecmp(schedalg, "random") && managerIsFull(manager)) {   // Drop Random

    }

            manager->attemptingToEnqueue = 0;

    QueueNode* newNode = enqueue(targetQueue, data);
    if (!newNode) {
        pthread_mutex_unlock(&manager->m_lock);
        return NULL;
    }
    enqueueSendSignals(manager);
    pthread_mutex_unlock(&manager->m_lock);

    return manager;
}


QueueNode* regularDequeueRequest(QueueManager* manager) {
    if (!manager) {
        return NULL;
    }

    pthread_mutex_lock(&manager->m_lock);
    while (!isEmpty(manager->m_vip) || manager->m_isVipThreadActive || isEmpty(manager->m_regular)) {
        pthread_cond_wait(&manager->m_condCanHandleRegular, &manager->m_lock);
    }

    void* data = dequeue(manager->m_regular);
    QueueNode* enqueuedNode = enqueue(manager->m_active, data);
    if (!enqueuedNode) {
        pthread_mutex_unlock(&manager->m_lock);
        return NULL;
    }
    pthread_mutex_unlock(&manager->m_lock);

    // Useful pointer if we want to efficiently remove this node from the queue in the future.
    return enqueuedNode;
}


void* vipDequeueRequest(QueueManager* manager) {
    if (!manager) {
        return NULL;
    }

    pthread_mutex_lock(&manager->m_lock);
    while (isEmpty(manager->m_vip)) {
        pthread_cond_wait(&manager->m_condCanHandleVip, &manager->m_lock);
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
    if (manager->attemptingToEnqueue) {     // the main thread will handle sending the correct signal.
        pthread_cond_signal(&manager->m_condNotFull);   
    } 
    else if (isEmpty(manager->m_vip) && !isEmpty(manager->m_regular)) { // wake up a regular worker thread if there are no VIP requests enqueued.
        pthread_cond_signal(&manager->m_condCanHandleRegular);
    }
    pthread_mutex_unlock(&manager->m_lock);
}


void handleSignalsForRegular(QueueManager* manager, QueueNode* node) {
    if (!manager || !node) {
        return;
    }

    pthread_mutex_lock(&manager->m_lock);
    removeNode(manager->m_active, node);
    if (manager->attemptingToEnqueue) {     // the main thread will handle sending the correct signal
        pthread_cond_signal(&manager->m_condNotFull);   
    } 
    else if (isEmpty(manager->m_vip) && !manager->m_isVipThreadActive && !isEmpty(manager->m_regular)) {  // wake up a regular worker thread if there are no VIP requests enqueued.
        pthread_cond_signal(&manager->m_condCanHandleRegular);
    } 
    else if (!isEmpty(manager->m_vip)) {    // wake up the VIP worker thread if there are VIP requests enqueued.
        pthread_cond_signal(&manager->m_condCanHandleVip);
    }
    pthread_mutex_unlock(&manager->m_lock);
}


/*
void toggleVipActive(QueueManager* manager) {
    if (!manager) {
        return;
    }

    pthread_mutex_lock(&manager->m_lock);
    manager->m_isVipThreadActive = (manager->m_isVipThreadActive) ? 0 : 1;
    pthread_mutex_unlock(&manager->m_lock);
}


int sendRegularSignal(QueueManager* manager) {
    if (!manager) {
        return 1;
    }

    pthread_mutex_lock(&manager->m_lock);
    pthread_cond_signal(&manager->m_condCanHandleRegular);
    pthread_mutex_unlock(&manager->m_lock);

    return 0;
}


int sendVipSignal(QueueManager* manager) {
    if (!manager) {
        return 1;
    }

    pthread_mutex_lock(&manager->m_lock);
    pthread_cond_signal(&manager->m_condCanHandleVip);
    pthread_mutex_unlock(&manager->m_lock);

    return 0;
}


int sendNotFullSignal(QueueManager* manager) {
    if (!manager) {
        return 1;
    }

    pthread_mutex_lock(&manager->m_lock);
    pthread_cond_signal(&manager->m_condNotFull);
    pthread_mutex_unlock(&manager->m_lock);

    return 0;
}


int isVipQueEmpty(QueueManager* manager) {
    if (!manager) {
        return -1;
    }

    int answer;
    pthread_mutex_lock(&manager->m_lock);
    answer = isEmpty(manager->m_vip);
    pthread_mutex_unlock(&manager->m_lock);

    return answer;
}


int isRegularQueEmpty(QueueManager* manager) {
    if (!manager) {
        return -1;
    }

    int answer;
    pthread_mutex_lock(&manager->m_lock);
    answer = isEmpty(manager->m_regular);
    pthread_mutex_unlock(&manager->m_lock);
    
    return answer;
}


int isVipActive(QueueManager* manager) {
    if (!manager) {
        return -1;
    }

    int answer;
    pthread_mutex_lock(&manager->m_lock);
    answer = manager->m_isVipThreadActive;
    pthread_mutex_unlock(&manager->m_lock);
    
    return answer;
}
*/