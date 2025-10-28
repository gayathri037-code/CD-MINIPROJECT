#ifndef XMLHTML_PARSER_H
#define XMLHTML_PARSER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Node Node;

typedef struct {
    char *key;
    char *value;
} Attr;

struct Node {
    char *name;        // Tag name or "#text" for text nodes
    char *text;        // For text nodes or concatenated text
    Attr *attrs;       // Not populated in this minimal version
    size_t attr_count;
    Node **children;
    size_t child_count;
};

// Parse a buffer (UTF-8 text). Returns root node containing children (virtual root named "#root").
Node *parse_xmlhtml(const char *buf);

// Free entire tree
void free_node(Node *n);

// Utilities
void print_tree(const Node *n, int indent);

// Simple stats: prints per-tag counts to stdout
void print_tag_stats(const Node *n);

#ifdef __cplusplus
}
#endif

#endif // XMLHTML_PARSER_H
