#ifndef __REQUEST_H__
#define __REQUEST_H__

#include "QueueManager.h"

typedef struct Threads_stats{
	int id;
	int stat_req;
	int dynm_req;
	int total_req;
} * threads_stats;

// handle a request
void requestHandle(int fd, struct timeval arrival, struct timeval dispatch, threads_stats t_stats, QueueManager* queManager);

//  Returns True/False if realtime event
int getRequestMetaData(int fd);

/**
 * @brief Checks if the URI ends with the suffix ".skip". If it does, trims it.
 * @param uri String to check. Must be a mutable string.
 * @return 1 if URI's suffix is ".skip", 0 otherwise.
 */
int checkSkipAndTrim(char* uri);

/**
 * @brief Checks if the currently handled request's URI ends with ".skip".
 * If it does, trims the ".skip" suffix, dequeues the latest regular request, and registers the dispatch time.
 * This function also increments the active count of the manager. Use decrementActiveCount() to decrement it after handling the dequeued request.
 * @param manager Pointer to the QueueManager.
 * @param uri The URI of the current request. Must be a mutable string.
 * @param isSkip Pointer to an integer. Will be set to 1 if the URI ends with ".skip" 
 * and the regular queue is not empty, 0 otherwise.
 * @returns Pointer to the dequeued request if the URI ends with ".skip" and the regular queue is not empty, NULL otherwise.
 */
Request* dequeuIfSkip(QueueManager* manager, char* uri, int* isSkip);

/**
 * @brief Safely decrements the active count of the manager.
 */
void decrementActiveCount(QueueManager* manager);

#endif	// __REQUEST_H__
