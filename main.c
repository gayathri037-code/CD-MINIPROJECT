#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

static char *read_file_all(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { perror("fopen"); return NULL; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return NULL; }
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t r = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[r] = '\0';
    return buf;
}

static void usage(void) {
    printf("Usage:\n");
    printf("  xmlhtml_parser --tree  <file>\n");
    printf("  xmlhtml_parser --stats <file>\n");
}

int main(int argc, char **argv) {
    if (argc != 3) { usage(); return 1; }
    const char *mode = argv[1];
    const char *path = argv[2];

    char *buf = read_file_all(path);
    if (!buf) { fprintf(stderr, "Failed to read %s\n", path); return 1; }

    Node *root = parse_xmlhtml(buf);
    free(buf);

    if (!root) { fprintf(stderr, "Parse failed\n"); return 1; }

    if (strcmp(mode, "--tree") == 0) {
        print_tree(root, 0);
    } else if (strcmp(mode, "--stats") == 0) {
        print_tag_stats(root);
    } else {
        usage();
        free_node(root);
        return 1;
    }

    free_node(root);
    return 0;
}
