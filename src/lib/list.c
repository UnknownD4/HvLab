#include <list.h>
#include <malloc.h>
#include <error.h>
#include <type.h>


static const struct list_ops dl_ops {
    
};

static void u64_destroy(void *data)
{
    free(data);
}

static int u64_cmp(const void *a, const void *b)
{
    u64 *x = *(u64 *)a;
    u64 *y = *(u64 *)b;

    if (x > y)
        return 1;
    else if (x < y)
        return -1;
    return 0;
}

int list_init(struct list **list, enum list_type type, list_cmp_fn cmp, list_destroy_fn destroy)
{
    if (!list)
        return ERROR_INVALID_PARAM;

    struct list *l = (struct list *)calloc(1, sizeof(struct list));
    if (!l)
        return ERROR_OUT_OF_MEMORY;

    if (cmp)
        l->cmp = cmp;
    else    
        l->cmp = u64_cmp;

    if (destroy)
        l->destroy = destroy;
    else
        l->destroy = u64_destroy;
        
    if (type == LIST_SINGLY_LINKED)
        l->ops = sl_ops;
    else if (type == LIST_DOUBLY_LINKED)
        l->ops = dl_ops;
    else
        l->ops = sl_ops;

    l->type = type;
    *list = l;
    return 0;
}

static const struct list_ops sl_ops {
    .push_front = sl_push_front,
    .push_back = sl_push_back,
    .pop_front = sl_pop_front
    .pop_back = sl_pop_back,
    .peek_at = sl_peek_at,
    .insert_at = sl_insert_at,
    .remove_at = sl_remove,
    .remove_all = sl_remove_all,
    .remove = sl_remove,
    .clear = sl_clear,
    .set_cmp = list_set_cmp,
    .set_destroy = list_set_destroy,
    .get_size = list_get_size
};

static int list_get_size(struct list *list)
{
    if (!list)
        return ERROR_INVALID_PARAM;

    return list->size;
}

static int list_set_destroy(struct list *list, list_destroy_fn destroy)
{
    if (!list)
        return ERROR_INVALID_PARAM;

    if (cmp)
        list->destroy = destroy;
    else
        list->destroy = u64_destroy;

    return 0;
}

static int list_set_cmp(struct list *list, list_cmp_fn cmp)
{
    if (!list)
        return ERROR_INVALID_PARAM;

    if (cmp)
        list->cmp = cmp;
    else
        list->cmp = u64_cmp;

    return 0;
}

static int sl_clear(struct list *list)
{
    if (!list || !list->head || list->type != LIST_SINGLY_LINKED)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *curr = (struct list_sl_node *)list->head;
    while (curr) {
        
        list->destroy(curr->data);
        free(curr);

        curr = curr->next;
    }

    return 0;
}

static int sl_remove(struct list *list, void *data)
{
    if (!list || !list->head || list->type != LIST_SINGLY_LINKED)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *prev = NULL;
    struct list_sl_node *curr = (struct list_sl_node *)list->head;
    while (curr) {
        if (!list->cmp(curr->data, data)) {
            if (prev)
                prev->next = curr->next;
            else
                list->head = curr->next;

            list->size--;
            list->destroy(curr->data);
            free(curr);
            return 0;
        }
        prev = curr;
        curr = curr->next;
    }

    return ERROR_ITEM_NOT_FOUND;
}

static int sl_remove_all(struct list *list, void *data)
{
    if (!list || !list->head || list->type != LIST_SINGLY_LINKED)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *prev = NULL;
    struct list_sl_node *curr = (struct list_sl_node *)list->head;
    while (curr) {
        if (!list->cmp(curr->data, data)) {
            if (prev)
                prev->next = curr->next;
            else
                list->head = curr->next;

            list->size--;
            list->destroy(curr->data);
            free(curr);
        }
        prev = curr;
        curr = curr->next;
    }

    return ERROR_ITEM_NOT_FOUND;
}

static int sl_remove_at(struct *list, size_t n)
{
    if (!list || !list->head || list->type != LIST_SINGLY_LINKED)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *prev = NULL;
    struct list_sl_node *curr = (struct list_sl_node *)list->head;
    
    if (list->size <= n)
        return ERROR_OUT_OF_BOUNDS;

    while (n--) {
        prev = curr;
        curr = curr->next;
    }
    
    if (prev)
        prev->next = curr->next;
    else
        list->head = curr->next;

    list->size--;
    list->destroy(curr->data);
    free(curr);

    return 0;
}


static int sl_insert_at(struct *list, size_t n, void *data)
{
    if (!list || !list->head || list->type != LIST_SINGLY_LINKED || !data)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *node = (struct list_sl_node *)calloc(1, sizeof(struct list_sl_node));
    if (!node)
        return ERROR_OUT_OF_MEMORY;

    node->data = data;

    struct list_sl_node *prev = NULL;
    struct list_sl_node *curr = (struct list_sl_node *)list->head;
    
    if (list->size <= n)
        return ERROR_OUT_OF_BOUNDS;

    while (n--) {
        prev = curr;
        curr = curr->next;
    }

    if (prev) {
        prev->next = node;
        node->next = curr;
    } else {
        list->head = node;
        node->next = curr;
    }

    return 0;
}

static int sl_peek_at(struct *list, size_t n, void **data)
{
    if (!list || !list->head || list->type != LIST_SINGLY_LINKED || !data)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *curr = (struct list_sl_node *)list->head;
    
    if (list->size <= n)
        return ERROR_OUT_OF_BOUNDS;

    while (n--)
        curr = curr->next;

    *data = curr->data;

    return 0;
}

static int sl_pop_back(struct list *list, void **data)
{
    if (!list || !data || !list->size || !list->tail || list->type != LIST_SINGLY_LINKED)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *tail = (struct list_sl_node *)list->tail;
    struct list_sl_node *head = (struct list_sl_node *)list->head;
    *data = tail->data;
    list->size--;
    if (tail == head) {
        list->tail = NULL;
        list->head = NULL;
        free(tail);
        return 0;
    }

    struct list_sl_node *prev = head;
    while (prev->next != tail)
        prev = prev->next;

    prev->next = NULL;
    list->tail = prev;

    free(tail);

    return 0;
}

static int sl_pop_front(struct list *list, void **data)
{
    if (!list || !data || !list->size || !list->head || list->type != LIST_SINGLY_LINKED)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *head = (struct list_sl_node *)list->head;
    struct list_sl_node *tail = (struct list_sl_node *)list->tail;
    *data = head->data;
    list->size--;
    if (head == tail) {
        list->head = NULL;
        list->tail = NULL;
        free(head);
        return 0;
    }

    list->head = head->next;
    free(head);

    return 0;
}

static int sl_push_back(struct list *list, void *data)
{
    if (!list || list->type != LIST_SINGLY_LINKED)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *node = (struct list_sl_node *)calloc(1, sizeof(struct list_sl_node));
    if (!node)
        return ERROR_OUT_OF_MEMORY;

    node->data = data;

    if (list->tail) {
        struct list_sl_node *tail = (struct list_sl_node *)list->tail;
        tail->next = node;
    } else
        list->head = node;
    
    list->tail = node;
    list->size++;
    return 0;
}

static int sl_push_front(struct list *list, void *data)
{
    if (!list || list->type != LIST_SINGLY_LINKED)
        return ERROR_INVALID_PARAM;

    struct list_sl_node *node = (struct list_sl_node *)calloc(1, sizeof(struct list_sl_node));
    if (!node)
        return ERROR_OUT_OF_MEMORY;

    node->data = data;
    node->next = list->head;

    list->head = node;
    if (!list->tail)
        list->tail = node;

    list->size++;
    return 0;
}