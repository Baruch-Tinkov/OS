#include "QueueNode.h"


// TODO: Add additional handling of malloc failure?
QueueNode* createNode() {
    QueueNode* newNode = (QueueNode*)malloc(sizeof(QueueNode));
    if (!newNode) {
        return NULL;
    }

    newNode->m_data = NULL;
    newNode->m_next = newNode;
    newNode->m_previous = newNode;

    return newNode;
}


void destroyNode(QueueNode* node) {
    if (node == NULL) {
        return;
    }
    
    free(node);
}