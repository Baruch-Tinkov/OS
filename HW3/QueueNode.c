#include "QueueNode.h"


QueueNode* createNode() {
    QueueNode* newNode = (QueueNode*)malloc(sizeof(QueueNode));
    if (!newNode) {
        fprintf(stderr, "malloc failed in createNode().\n");
        return NULL;
    }

    newNode->m_data = NULL;
    newNode->m_next = newNode;
    newNode->m_previous = newNode;

    return newNode;
}


void destroyNode(QueueNode* node) {
    if (!node) {
        return;
    }
    
    free(node);
}