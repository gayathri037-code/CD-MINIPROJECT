#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static Node *make_node(const char *name, const char *text) {
    Node *n = (Node *)calloc(1, sizeof(Node));
    if (name) {
        n->name = strdup(name);
    }
    if (text) {
        n->text = strdup(text);
    }
    return n;
}

static void append_child(Node *parent, Node *child) {
    parent->children = (Node **)realloc(parent->children, sizeof(Node *) * (parent->child_count + 1));
    parent->children[parent->child_count++] = child;
}

void free_node(Node *n) {
    if (!n) return;
    if (n->name) free(n->name);
    if (n->text) free(n->text);
    for (size_t i = 0; i < n->child_count; ++i) free_node(n->children[i]);
    free(n->children);
    for (size_t i = 0; i < n->attr_count; ++i) {
        free(n->attrs[i].key);
        free(n->attrs[i].value);
    }
    free(n->attrs);
    free(n);
}

static const char *void_tags[] = {
    "area","base","br","col","embed","hr","img","input","link","meta","param","source","track","wbr", NULL
};

static int is_void_tag(const char *name) {
    for (int i = 0; void_tags[i]; ++i) if (strcasecmp(void_tags[i], name) == 0) return 1;
    return 0;
}

static void skip_ws(const char **p) {
    while (**p && isspace((unsigned char)**p)) (*p)++;
}

static char *strndup_s(const char *s, size_t n) {
    char *r = (char *)malloc(n + 1);
    if (!r) return NULL;
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

static char *trim_dup(const char *s, size_t n) {
    size_t a = 0, b = n;
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b-1])) b--;
    if (a >= b) return strdup("");
    return strndup_s(s + a, b - a);
}

static int is_all_ws(const char *s) {
    for (; *s; ++s) if (!isspace((unsigned char)*s)) return 0; return 1;
}

Node *parse_xmlhtml(const char *buf) {
    const char *p = buf;
    Node *root = make_node("#root", NULL);

    // simple stack
    size_t cap = 16, top = 0;
    Node **stack = (Node **)malloc(sizeof(Node *) * cap);
    stack[top++] = root;

    while (*p) {
        if (*p == '<') {
            // Handle comments <!-- ... --> and doctype <!DOCTYPE ...>
            if (!strncmp(p, "<!--", 4)) {
                const char *end = strstr(p + 4, "-->");
                p = end ? end + 3 : p + 4;
                continue;
            }
            if (!strncmp(p, "<!DOCTYPE", 9) || !strncmp(p, "<!doctype", 9)) {
                const char *end = strchr(p, '>');
                p = end ? end + 1 : p + 9;
                continue;
            }

            const char *start = ++p; // skip '<'
            int is_end = 0;
            if (*start == '/') { is_end = 1; start++; }

            // Tag name
            const char *q = start;
            while (*q && (isalnum((unsigned char)*q) || *q=='-' || *q=='_' )) q++;
            if (q == start) { // malformed, skip one char
                p = start + 1; continue;
            }
            char *tname = strndup_s(start, (size_t)(q - start));

            // Scan to end '>' while detecting self-closing '/>'
            int self_close = 0;
            const char *gt = q;
            while (*gt && *gt != '>') {
                if (*gt == '"') { gt++; while (*gt && *gt != '"') gt++; if (*gt=='"') gt++; continue; }
                if (*gt == '\'') { gt++; while (*gt && *gt != '\'') gt++; if (*gt=='\'') gt++; continue; }
                gt++;
            }
            if (!gt) { free(tname); break; }
            // check for '/>'
            const char *back = gt;
            while (back > q && isspace((unsigned char)back[-1])) back--;
            if (back > q && back[-1] == '/') self_close = 1;

            p = gt + 1; // move past '>'

            if (is_end) {
                // pop until we find matching name
                size_t i = top;
                while (i > 0) {
                    Node *cur = stack[i-1];
                    if (cur->name && strcasecmp(cur->name, tname) == 0) { top = i - 1; break; }
                    i--;
                }
                free(tname);
                continue;
            } else {
                Node *n = make_node(tname, NULL);
                free(tname);
                append_child(stack[top-1], n);
                // push if not self-closing and not HTML-void
                if (!self_close && !is_void_tag(n->name)) {
                    if (top >= cap) { cap *= 2; stack = (Node **)realloc(stack, sizeof(Node *) * cap); }
                    stack[top++] = n;
                }
                continue;
            }
        } else {
            // text node until next '<'
            const char *t0 = p;
            while (*p && *p != '<') p++;
            char *txt = strndup_s(t0, (size_t)(p - t0));
            char *trim = trim_dup(txt, strlen(txt));
            free(txt);
            if (trim && *trim && !is_all_ws(trim)) {
                Node *tn = make_node("#text", trim);
                append_child(stack[top-1], tn);
            }
            free(trim);
        }
    }

    free(stack);
    return root;
}

static void print_indent(int n) {
    for (int i = 0; i < n; ++i) putchar(' ');
}

void print_tree(const Node *n, int indent) {
    if (!n) return;
    print_indent(indent);
    if (strcmp(n->name, "#text") == 0) {
        printf("\"%s\"\n", n->text ? n->text : "");
    } else {
        printf("<%s>\n", n->name);
        for (size_t i = 0; i < n->child_count; ++i) {
            print_tree(n->children[i], indent + 2);
        }
    }
}

typedef struct { char *name; size_t count; } NameCount;

static void count_tags_rec(const Node *n, NameCount **arr, size_t *len) {
    if (!n) return;
    if (strcmp(n->name, "#text") != 0 && strcmp(n->name, "#root") != 0) {
        // find
        for (size_t i = 0; i < *len; ++i) {
            if (strcasecmp((*arr)[i].name, n->name) == 0) { (*arr)[i].count++; goto after; }
        }
        *arr = (NameCount *)realloc(*arr, sizeof(NameCount) * (*len + 1));
        (*arr)[*len].name = strdup(n->name);
        (*arr)[*len].count = 1;
        (*len)++;
    }
after:
    for (size_t i = 0; i < n->child_count; ++i) count_tags_rec(n->children[i], arr, len);
}

void print_tag_stats(const Node *n) {
    NameCount *arr = NULL; size_t len = 0;
    count_tags_rec(n, &arr, &len);
    for (size_t i = 0; i < len; ++i) {
        printf("%s: %zu\n", arr[i].name, arr[i].count);
        free(arr[i].name);
    }
    free(arr);
}
