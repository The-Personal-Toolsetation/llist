# llist

`llist` is a small singly linked list for embedded systems. Nodes come from a pool that the caller provides, so the library never calls `malloc`. Each list stores `void *` pointers to caller-owned data, and `llist_append` ignores data that is already in the list.

## Files

| File | Description |
| ------ | ------------- |
| `llist.h` | Public API, types and return codes |
| `llist.c` | Implementation |

## Features

- No dynamic memory allocation; the caller supplies the node array.
- A pool can be shared by several lists, or each list can have its own pool.
- Stores data pointers, not copies; the caller owns the data.
- Duplicate-free append: appending a pointer that is already in the list is a no-op that reports success.
- Append and remove both scan the list, so each costs O(n).

## Requirements

- C99 or later.
- Standard header: `<stdint.h>`, `<stdbool.h>`.

## Integration

Add `llist.c` to your build and include `llist.h`:

```c
#include "llist.h"
```

## Setting up a pool

Declare the node array and the pool with static storage, then initialize both before any list is used:

```c
#include "llist.h"

#define PENDING_NODES 16U

static llist_node_t pending_nodes[PENDING_NODES];
static llist_pool_t pending_pool;
static llist_t pending;

void app_init(void)
{
  llist_pool_init(&pending_pool, pending_nodes, PENDING_NODES);
  llist_init(&pending, &pending_pool);
}
```

The node array and the pool must stay valid for as long as any list uses them.

## API

### Types

```c
typedef struct llist_node_t {
  void *data;
  struct llist_node_t *next;
} llist_node_t;

typedef struct llist_pool_t {
  llist_node_t *free;
} llist_pool_t;

typedef struct llist_t {
  llist_node_t *head;
  llist_node_t *tail;
  uint32_t size;
  llist_pool_t *pool;
} llist_t;
```

Treat the fields as private. Use the functions below to access the list.

### Return codes

| Macro | Value | Meaning |
| ------- | ------- | ---------- |
| `RET_LLIST_OK` | `0x01` | Operation succeeded |
| `RET_LLIST_NG` | `0x00` | Operation failed (NULL argument, list not bound to a pool, or pool exhausted) |

`llist_remove` returns `bool` instead; see Known issues.

### Functions

| Function | Description |
| ---------- | ------------- |
| `uint32_t llist_pool_init(llist_pool_t *pool, llist_node_t *nodes, uint32_t count)` | Link the `count` entries of `nodes` into the pool's free list. Returns `RET_LLIST_NG` if `pool` or `nodes` is NULL, or `count` is 0. Calling it again on a pool in use discards the nodes that lists are holding. |
| `void llist_init(llist_t *list, llist_pool_t *pool)` | Set `list` to empty and bind it to `pool`. Does not release nodes. Does nothing if `list` is NULL. Call `llist_clear` first if `list` still holds nodes. |
| `void llist_clear(llist_t *list)` | Return every node in `list` to its pool, then set the list to empty. Does nothing if `list` is NULL. |
| `bool llist_is_empty(llist_t *list)` | Returns `true` if `size` is 0. Returns `true` if `list` is NULL. |
| `uint32_t llist_append(llist_t *list, void *data)` | Add `data` to the end of the list. Returns `RET_LLIST_OK` if `data` was added or was already in the list. Returns `RET_LLIST_NG` if `list` or `data` is NULL, `list` is not bound to a pool, or the pool has no free node. |
| `bool llist_remove(llist_t *list, void *data)` | Remove the first node whose `data` equals `data`, and return its node to the pool. Returns `true` on success, `false` if `list` or `data` is NULL or no node matches. |

## Usage

```c
#include "llist.h"

#define PENDING_NODES 16U

static llist_node_t pending_nodes[PENDING_NODES];
static llist_pool_t pending_pool;
static llist_t pending;

void app_init(void)
{
  llist_pool_init(&pending_pool, pending_nodes, PENDING_NODES);
  llist_init(&pending, &pending_pool);
}

void app_reset(void)
{
  llist_clear(&pending);
}

void job_submit(void *job)
{
  if (llist_append(&pending, job) == RET_LLIST_NG) {
    /* pool exhausted or invalid argument */
  }
}

void job_cancel(void *job)
{
  if (llist_remove(&pending, job)) {
    /* job was pending and is now removed */
  }
}
```

## Behavior notes

- Duplicate check compares pointer values, not the data they point to.
- `llist_append` adds nodes at the tail. `llist_remove` keeps `head`, `tail` and `size` consistent, including when the removed node is the only node.
- Each `llist_append` scans the list first, so filling a list of `n` items costs O(n²) in total.
- `llist_init` does not release nodes. Call `llist_clear` before re-initializing a list that may still hold nodes, otherwise those nodes are lost from the pool.
- Lists that share a pool compete for its nodes. One list can use up the pool and make another list's `llist_append` fail. Size a shared pool for the sum of the lists' maximum sizes.

## Known issues

1. **Not safe for concurrent use.** The pool free list and each list are plain data with no locking. Calls from an ISR and a task, or from two tasks, can corrupt them. This also applies to a pool shared between lists. Protect calls externally, for example with a critical section.
2. **`llist_remove` returns `bool`.** The coding standard asks action functions to return an error code. It is kept as `bool` because the previous caller in `uedp_ocesvc.c` tests its result directly on uEDP framework. Changing it to an error code would require changing that caller, which is not worth the effort for a function that is rarely used.
3. **Duplicate check is O(n) per append.** It cannot be avoided without an extra data structure, so large lists are slow to build.
