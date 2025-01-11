#ifndef SERVERSTRUCTS_H
#define SERVERSTRUCTS_H

/*  Stores the arguments with which the server was created.
*/
typedef struct ServerConfig {
    int port;
    int numThreads;
    int queueSize;
    char* schedalg;
} ServerConfig;


/*  Stores all data relevant to a request.
*/
typedef struct Request {
    int fd;
    int isVip;
    struct timeval arrival;
} Request;



#endif // SERVERSTRUCTS_H