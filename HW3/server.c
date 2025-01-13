#include "segel.h"
#include "request.h"
#include "QueueManager.h"

// 
// server.c: A very, very simple web server
//
// To run:
//  ./server <portnum (above 2000)>
//
// Repeatedly handles HTTP requests sent to this port number.
// Most of the work is done within routines written in request.c
//

// Thread-safe queue manager. Responsible to syncronize enqueues and dequeues to and from the correct queues.
QueueManager* queManager;

// Array of all worker threads stats. threads[0] contains the stats of the VIP worker thread.
threads_stats* workerThreadsStats;    


void* doWork(void* threadStats) {
    if (!threadStats) {
        fprintf(stderr, "Illegal argument in doWork.\n");
        exit(1);
    }

    threads_stats stats = (threads_stats)threadStats;
    int id = stats->id;

    if (id == 0) {   // vip thread
        while (1) {
            Request* request = (Request*)vipDequeueRequest(queManager);
            struct timeval currentTime;
            if (gettimeofday(&currentTime, NULL)) {
                fprintf(stderr, "gettimeofday failed\n");
                exit(1);
            }
            timersub(&currentTime, &request->arrival, &request->dispatch);
            requestHandle(request->connfd, request->arrival, request->dispatch, workerThreadsStats[id], queManager);
            Close(request->connfd);
            free(request);
            handleSignalsForThread(queManager, 1);
        }
    } else {        // regular thread
        while (1) {
            Request* request = (Request*)regularDequeueRequest(queManager);
            struct timeval currentTime;
            if (gettimeofday(&currentTime, NULL)) {
                fprintf(stderr, "gettimeofday failed\n");
                exit(1);
            }
            timersub(&currentTime, &request->arrival, &request->dispatch);
            requestHandle(request->connfd, request->arrival, request->dispatch, workerThreadsStats[id], queManager);
            Close(request->connfd);
            free(request);
            handleSignalsForThread(queManager, 0);
        }
    }
    return NULL;
}


/**
 * @param config the ServerConfig struct where schedalg is stored.
 * @returns true if schedalg is legal, false otherwise.
 */  
int isLegalSchedAlg(ServerConfig* config) {
    return (!strcasecmp(config->schedalg, "block")  ||
            !strcasecmp(config->schedalg, "dt")     ||
            !strcasecmp(config->schedalg, "dh")     ||
            !strcasecmp(config->schedalg, "bf")     ||
            !strcasecmp(config->schedalg, "random")) ? 1 : 0;
}


// HW3: Parse the new arguments too
void getargs(ServerConfig* config, int argc, char *argv[])
{
    if (argc < 5) {
        fprintf(stderr, "Usage: %s <port> <threads> <queue_size> <schedalg>\n", argv[0]);
        exit(1);
    }

    config->port = atoi(argv[1]);
    config->numThreads = atoi(argv[2]);
    config->queueSize = atoi(argv[3]);
    strcpy(config->schedalg, argv[4]);
}









int main(int argc, char *argv[])
{
    struct sockaddr_in clientaddr;
    int listenfd, clientlen;
    ServerConfig config;

    // Populate config with the server's arguments
    getargs(&config, argc, argv);
    if (config.port < 1024 || config.numThreads <= 0 || config.queueSize <= 0 || !isLegalSchedAlg(&config)) {
        fprintf(stderr, "Illegal argument.\n");
        exit(1);
    }

    // Array of all worker threads. workerThreads[0] is the VIP worker thread.
    pthread_t* workerThreads = malloc(sizeof(pthread_t) * (config.numThreads + 1));

    // Create the array of worker threads stats.
    workerThreadsStats = malloc(sizeof(threads_stats) * (config.numThreads + 1));

    // Create the queue manager which handles enqueuing, dequeuing, etc.
    queManager = createManager(config.queueSize, config.schedalg);

    if (!workerThreads || !workerThreadsStats || !queManager) {
        fprintf(stderr, "malloc failed.\n");
        exit(1);
    }

    // Create N+1 threads, give them IDs, and create a threads_stats struct for each thread,
    // which is then placed in the workerThreadsStats array
    for (int i = 0 ; i <= config.numThreads ; i++) {
        workerThreadsStats[i] = malloc(sizeof(threads_stats));

        if (!workerThreadsStats[i]) {
            fprintf(stderr, "malloc failed.\n");
            exit(1);
        }
        workerThreadsStats[i]->id = i;
        workerThreadsStats[i]->stat_req = 0;
        workerThreadsStats[i]->dynm_req = 0;
        workerThreadsStats[i]->total_req = 0;
        if (pthread_create(&workerThreads[i], NULL, doWork, (void*)workerThreadsStats[i])) {
            fprintf(stderr, "pthread_create failed.\n");
            exit(1);
        }
    }

    listenfd = Open_listenfd(config.port);

    // Accept requests and enqueue them according to the schedalg (config.schedalg)
    while (1) {
        clientlen = sizeof(clientaddr);

        Request* request = (Request*)malloc(sizeof(Request));
        if (!request) {
            fprintf(stderr, "malloc failed\n");
            exit(1);
        }
        request->arrival.tv_sec = 0;
        request->arrival.tv_usec = 0;
        request->dispatch.tv_sec = 0;
        request->dispatch.tv_usec = 0;
        request->connfd = Accept(listenfd, (SA *)&clientaddr, (socklen_t *)&clientlen);
        if (gettimeofday(&request->arrival, NULL)) {
            fprintf(stderr, "gettimeofday failed\n");
            exit(1);
        }
        request->isVip = getRequestMetaData(request->connfd);
        if (!enqueueRequest(queManager, (void*)request)) {
            fprintf(stderr, "enqueueRequest failed.\n");
            exit(1);
        }
    }
}



    


 
