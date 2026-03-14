#pragma once

#include <types.h>

typedef int (*list_cmp_fn)(const void *a, const void *b);
typedef void (*list_destroy_fn)(void *data);

enum list_type {
    LIST_SINGLY_LINKED = 0,
    LIST_DOUBLY_LINKED = 1
};

struct list_sl_node {
    void *data;
    struct list_sl_node *next;
};

struct list_dl_node {
    void *data;
    struct list_dl_node *prev;
    struct list_dl_node *next;
};

struct list {
    void *head;
    void *tail;
    size_t size;
    enum list_type type;
    list_cmp_fn cmp;
    list_destroy_fn destroy;
    const struct list_ops *ops;
};

struct list_ops {
    int (*push_front)(struct list *, void *);
    int (*push_back)(struct list *, void *);
    int (*pop_front)(struct list *, void **);
    int (*pop_back)(struct list *, void **);
    int (*peek_at)(struct *, size_t, void **);
    int (*insert_at)(struct list *, size_t, void *);
    int (*remove_at)(struct list *, size_t);
    int (*remove_all)(struct list *, void *);
    int (*remove)(struct list *, void *);
    int (*clear)(struct list *);
    int (*set_cmp)(struct list *, list_cmp_fn);
    int (*set_destroy)(struct list *, list_destroy_fn);
    size_t (*get_size)(struct list *);
};

int list_init(struct list **list, enum list_type type);