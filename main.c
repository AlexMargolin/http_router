#include <stdio.h>
#include <string.h>

#define TREE_NODE_POOL_SIZE 8096
#define TREE_STRINGS_POOL_SIZE 8096

typedef struct radix_tree_node_t {
    char *prefix;
    struct radix_tree_node_t *next_child;
    struct radix_tree_node_t *next_sibling;
    void *data;
} radix_tree_node_t;

typedef struct {
    char strings[TREE_STRINGS_POOL_SIZE];
    radix_tree_node_t nodes[TREE_NODE_POOL_SIZE];
    int next_free_node;
    char *next_free_string;
} radix_tree_t;

radix_tree_t new_radix_tree() {
    radix_tree_t tree;
    memset(&tree.nodes, 0, sizeof(tree.nodes));
    memset(&tree.strings, 0, sizeof(tree.strings));
    tree.next_free_node = 0;
    tree.next_free_string = &tree.strings[0];
    return tree;
}

radix_tree_node_t *new_radix_node(radix_tree_t *tree, const char *word, void *data) {
    if (tree->next_free_node >= TREE_NODE_POOL_SIZE) {
        return NULL;
    }

    const size_t len = strlen(word);
    if (tree->next_free_string + len + 1 > tree->strings + TREE_STRINGS_POOL_SIZE) {
        return NULL;
    }

    radix_tree_node_t *node = &tree->nodes[tree->next_free_node++];
    node->prefix = tree->next_free_string;
    strcpy(node->prefix, word);
    tree->next_free_string += len + 1;

    node->data = data;
    node->next_child = NULL;
    node->next_sibling = NULL;
    return node;
}

static size_t get_common_prefix_len(const char *a, const char *b) {
    size_t i = 0;
    while (a[i] && b[i] && a[i] == b[i]) {
        i++;
    }
    return i;
}

static radix_tree_node_t *find_child(radix_tree_node_t *parent, char c, radix_tree_node_t **prev) {
    radix_tree_node_t *child = parent->next_child;
    if (prev) *prev = NULL;
    while (child) {
        if (child->prefix[0] == c) {
            return child;
        }
        if (prev) *prev = child;
        child = child->next_sibling;
    }
    return NULL;
}

void add_string(radix_tree_t *tree, const char *word, void *data) {
    if (tree->next_free_node == 0) {
        new_radix_node(tree, word, data);
        return;
    }

    radix_tree_node_t *current = &tree->nodes[0];
    const char *remaining = word;

    while (1) {
        size_t common_len = get_common_prefix_len(current->prefix, remaining);
        size_t prefix_len = strlen(current->prefix);

        if (common_len < prefix_len) {
            radix_tree_node_t *split_node = new_radix_node(tree, current->prefix + common_len, current->data);
            if (!split_node) return;
            split_node->next_child = current->next_child;

            current->prefix[common_len] = '\0';
            current->data = NULL;
            current->next_child = split_node;
        }

        if (remaining[common_len] != '\0') {
            remaining += common_len;
            radix_tree_node_t *prev = NULL;
            radix_tree_node_t *child = find_child(current, remaining[0], &prev);

            if (child) {
                current = child;
                continue;
            } else {
                radix_tree_node_t *new_node = new_radix_node(tree, remaining, data);
                if (!new_node) return;
                if (prev) {
                    prev->next_sibling = new_node;
                } else {
                    current->next_child = new_node;
                }
                return;
            }
        } else {
            current->data = data;
            return;
        }
    }
}

void *search_string(radix_tree_t *tree, const char *word) {
    if (tree->next_free_node == 0) {
        return NULL;
    }

    radix_tree_node_t *current = &tree->nodes[0];
    const char *remaining = word;

    while (1) {
        size_t common_len = get_common_prefix_len(current->prefix, remaining);
        if (current->prefix[common_len] != '\0') {
            return NULL;
        }

        if (remaining[common_len] != '\0') {
            remaining += common_len;
            radix_tree_node_t *child = find_child(current, remaining[0], NULL);
            if (child) {
                current = child;
                continue;
            } else {
                return NULL;
            }
        } else {
            return current->data;
        }
    }
}

void handle_func_1() {
    printf("Handler #1\n");
}

void handle_func_2() {
    printf("Handler #1\n");
}

void handle_func_3() {
    printf("Handler #1\n");
}

int main() {
    radix_tree_t tree = new_radix_tree();

    add_string(&tree, "/api/v1/health", &handle_func_1);
    add_string(&tree, "/api/v1/version", &handle_func_2);
    add_string(&tree, "/", &handle_func_3);
    
    void (*handler)() = search_string(&tree, "/api/v1/");
    if (handler) {
        handler();
    }
    
    return 0;
}
