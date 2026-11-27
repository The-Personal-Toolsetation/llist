/** ANCHOR - Cài đặt danh sách liên kết (llist) cho hệ thống UEDP
 * @file llist.c
 * @author Shang Huang
 * @version 0.1
 * @date 2026-07-07
 * @copyright MIT License
 */
#include <stddef.h>

#include "llist.h"

uint32_t llist_pool_init(llist_pool_t *pool, llist_node_t *nodes, uint32_t count) {
	uint32_t i;

	if (pool == NULL)
		return RET_LLIST_NG;

	pool->free = NULL;
	if (nodes == NULL || count == 0)
		return RET_LLIST_NG;

	for (i = 0; i < count - 1U; i++) {
		nodes[i].data = NULL;
		nodes[i].next = &nodes[i + 1U];
	}
	nodes[count - 1U].data = NULL;
	nodes[count - 1U].next = NULL;
	pool->free = nodes;

	return RET_LLIST_OK;
}

static llist_node_t *llist_alloc_node(llist_pool_t *pool) {
	llist_node_t *node = pool->free;

	if (node != NULL) {
		pool->free = node->next;
		node->next = NULL;
	}

	return node;
}

static void llist_free_node(llist_pool_t *pool, llist_node_t *node) {
	node->data = NULL;
	node->next = pool->free;
	pool->free = node;
}

void llist_init(llist_t *list, llist_pool_t *pool) {
	if (list == NULL)
		return;

	list->head = NULL;
	list->tail = NULL;
	list->size = 0;
	list->pool = pool;
}

void llist_clear(llist_t *list) {
	llist_node_t *node;
	llist_node_t *next;

	if (list == NULL)
		return;

	node = list->head;
	while (node != NULL) {
		next = node->next;
		llist_free_node(list->pool, node);
		node = next;
	}

	llist_init(list, list->pool);
}

bool llist_is_empty(llist_t *list) {
	return list == NULL || list->size == 0;
}

uint32_t llist_append(llist_t *list, void *data) {
	llist_node_t *node;
	llist_node_t *cur;

	if (list == NULL || data == NULL || list->pool == NULL)
		return RET_LLIST_NG;

	for (cur = list->head; cur != NULL; cur = cur->next) {
		if (cur->data == data)
			return RET_LLIST_OK;
	}

	node = llist_alloc_node(list->pool);
	if (node == NULL)
		return RET_LLIST_NG;

	node->data = data;
	if (list->head == NULL)
		list->head = node;
	else
		list->tail->next = node;
	list->tail = node;
	list->size++;

	return RET_LLIST_OK;
}

bool llist_remove(llist_t *list, void *data) {
	llist_node_t *cur;
	llist_node_t *prev;

	if (list == NULL || data == NULL)
		return false;

	prev = NULL;
	for (cur = list->head; cur != NULL; cur = cur->next) {
		if (cur->data == data)
			break;
		prev = cur;
	}

	if (cur == NULL)
		return false;

	if (prev == NULL)
		list->head = cur->next;
	else
		prev->next = cur->next;

	if (cur == list->tail)
		list->tail = prev;

	llist_free_node(list->pool, cur);
	list->size--;

	return true;
}
