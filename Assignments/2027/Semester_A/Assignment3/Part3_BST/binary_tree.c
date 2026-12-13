#include "binary_tree.h"
#include <stdlib.h>
#include <stdio.h>

TreeNode* createNode(int data) {
    TreeNode *node = (TreeNode*)malloc(sizeof(TreeNode));
    if(node == NULL){
        return NULL;
    }
    node->data = data;
    node->left = NULL;
    node->right = NULL;
    omp_init_lock(&(node->lock));
    return node;
}

void inorderTraversal(TreeNode* root) {
    if(root == NULL) {
        return;
    }
    inorderTraversal(root->left);
    printf("%d ", root->data);
    inorderTraversal(root->right);
}

void freeTree(TreeNode *root) {
    if(root == NULL){
        return;
    }
    freeTree(root->left);
    freeTree(root->right);
    omp_destroy_lock(&(root->lock));
    free(root);
}

bool searchNode(TreeNode* root, int data) {
    if(root == NULL) {
        return false;
    }
    TreeNode *curr = root;
    omp_set_lock(&(curr->lock));

    while (curr != NULL) {
        if(curr->data == data) {
            omp_unset_lock(&(curr->lock));
            return true;
        }
        TreeNode *next = (data < curr->data) ? curr->left : curr->right;
        if(next == NULL) {
            omp_unset_lock(&(curr->lock));
            return false;
        }
        omp_set_lock(&(next->lock));
        omp_unset_lock(&(curr->lock));
        curr = next;
    }
    return false;
}

TreeNode *findMin(TreeNode* root) {
    if(root == NULL) {
        return NULL;
    }
    TreeNode *curr = root;
    omp_set_lock(&(curr->lock));
    
    while(curr->left != NULL) {
        TreeNode *next = curr->left;
        omp_set_lock(&(next->lock));
        omp_unset_lock(&(curr->lock));
        curr = next;    
    }
    omp_unset_lock(&(curr->lock));
    return curr; 
}   

TreeNode *insertNode(TreeNode *root, int data) {
    if (root == NULL) {
        return createNode(data);
    }

    TreeNode *curr = root;
    omp_set_lock(&curr->lock);

    while (true) {
        if (data == curr->data) {
            omp_unset_lock(&curr->lock);
            return root;
        } else if (data < curr->data) {
            if (curr->left == NULL) {
                curr->left = createNode(data);
                omp_unset_lock(&curr->lock);
                return root;
            }
            TreeNode *next = curr->left;
            omp_set_lock(&next->lock);
            omp_unset_lock(&curr->lock);
            curr = next;
        } else {
            if (curr->right == NULL) {
                curr->right = createNode(data);
                omp_unset_lock(&curr->lock);
                return root;
            }
            TreeNode *next = curr->right;
            omp_set_lock(&next->lock);
            omp_unset_lock(&curr->lock);
            curr = next;
        }
    }
}

TreeNode *deleteNode(TreeNode *root, int data) {
    if (root == NULL) {
        return NULL;
    }

    TreeNode *parent = NULL;
    TreeNode *curr = root;
    omp_set_lock(&curr->lock);

    /* Walk down holding both parent and curr locked. */
    while (curr != NULL && curr->data != data) {
        TreeNode *next = (data < curr->data) ? curr->left : curr->right;
        if (next == NULL) {
            omp_unset_lock(&curr->lock);
            if (parent != NULL) {
                omp_unset_lock(&parent->lock);
            }
            return root;
        }
        omp_set_lock(&next->lock);
        if (parent != NULL) {
            omp_unset_lock(&parent->lock);
        }
        parent = curr;
        curr = next;
    }

    /* Case 1 & 2: curr has 0 or 1 child. */
    if (curr->left == NULL || curr->right == NULL) {
        TreeNode *child = (curr->left != NULL) ? curr->left : curr->right;

        if (parent == NULL) {
            /* Deleting the root itself (only happens in single-threaded setup). */
            omp_unset_lock(&curr->lock);
            omp_destroy_lock(&curr->lock);
            free(curr);
            return child;
        }

        if (parent->left == curr) {
            parent->left = child;
        } else {
            parent->right = child;
        }

        omp_unset_lock(&curr->lock);
        omp_destroy_lock(&curr->lock);
        free(curr);
        omp_unset_lock(&parent->lock);
        return root;
    }

    /* Case 3: curr has 2 children.
     * We only replace curr->data (never unlink curr), so parent can be unlocked now. */
    if (parent != NULL) {
        omp_unset_lock(&parent->lock);
    }

    TreeNode *succParent = curr;
    TreeNode *succ = curr->right;
    omp_set_lock(&succ->lock);

    while (succ->left != NULL) {
        TreeNode *next = succ->left;
        omp_set_lock(&next->lock);
        if (succParent != curr) {
            omp_unset_lock(&succParent->lock);
        }
        succParent = succ;
        succ = next;
    }

    curr->data = succ->data;

    if (succParent == curr) {
        curr->right = succ->right;
    } else {
        succParent->left = succ->right;
    }

    omp_unset_lock(&succ->lock);
    omp_destroy_lock(&succ->lock);
    free(succ);

    if (succParent != curr) {
        omp_unset_lock(&succParent->lock);
    }
    omp_unset_lock(&curr->lock);
    return root;

}
    