#ifndef QUEUENODE_H
#define QUEUENODE_H

#include <stdlib.h>
#include <stdio.h>

/* Node used in Queue. 
*/
typedef struct QueueNode {
    void* m_data;
    struct QueueNode* m_next;
    struct QueueNode* m_previous;
} QueueNode;

/*  @brief Make sure to call destroyNode to avoid memory leaks.
    @returns A new QueueNode on success, NULL on failure.
*/
QueueNode* createNode();

/*  @brief Does NOT free any internal data stored in the node.
    @param node QueueNode pointer to destroy.
*/
void destroyNode(QueueNode* node);

#endif // QUEUENODE_H