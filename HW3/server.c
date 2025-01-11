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






/*  @param config the ServerConfig struct where schedalg is stored.
    @returns true if schedalg is legal, false otherwise.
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
    int listenfd, connfd, clientlen;
    ServerConfig config;
    getargs(&config, argc, argv);
    if (config.port < 1024 || config.numThreads <= 0 || config.queueSize <= 0 || !isLegalSchedAlg(&config)) {
        fprintf(stderr, "Illegal argument.\n");
        exit(1);
    }

    // 
    // HW3: Create some threads...
    //
    pthread_t* threads = malloc(sizeof(*threads) * config.numThreads);
    if (!threads) {
        fprintf(stderr, "Malloc failed.\n");
        exit(1);
    }
    for (int i = 0 ; i < config.numThreads ; i++) {

    }

    listenfd = Open_listenfd(config.port);
    while (1) {
        clientlen = sizeof(clientaddr);
        connfd = Accept(listenfd, (SA *)&clientaddr, (socklen_t *)&clientlen);
        // 
        // HW3: In general, don't handle the request in the main thread.
        // Save the relevant info in a buffer and have one of the worker threads 
        // do the work. 
        // 
        // only for demostration purposes:
        threads_stats t = malloc(sizeof(threads_stats));
        t->id = 0;
        t->stat_req = 0;
        t->dynm_req = 0;
        t->total_req = 0;
        struct timeval arrival, dispatch;
        dispatch.tv_sec = 0; dispatch.tv_usec = 0;
        arrival.tv_sec = 0; arrival.tv_usec = 0;
        // only for demostration purposes
        requestHandle(connfd, arrival, dispatch, t);
        free(t);
        Close(connfd);
    }
}



    


 
