#ifndef SERVERSTRUCTS_H
#define SERVERSTRUCTS_H

/*  Stores the arguments with which the server was created.
*/
typedef struct ServerConfig {
    int port;
    int numThreads;
    int queueSize;
    char schedalg[7];
} ServerConfig;


/*  Stores all data relevant to a request.
*/
typedef struct Request {
    int connfd;
    int isVip;
    struct timeval arrival;
    struct timeval dispatch;
} Request;




#endif // SERVERSTRUCTS_H