#include <scc_strpool.h>

void scc_strpool_init(scc_strpool_t *pool) {
    scc_hashtable_cstr_init(&pool->ht);
}

const char *scc_strpool_intern(scc_strpool_t *pool, const char *str) {
    void *existing = scc_hashtable_get(&pool->ht, str);
    if (existing) {
        return existing;
    }

    usize len = scc_strlen(str) + 1;
    char *new_str = scc_malloc(len);
    if (!new_str) {
        LOG_ERROR("strpool: Failed to allocate memory for string");
        return nullptr;
    }
    scc_memcpy(new_str, str, len);

    scc_hashtable_set(&pool->ht, new_str, new_str);
    return new_str;
}

void scc_strpool_drop(scc_strpool_t *pool) {
    // Free all interned string allocations before dropping the hash table
    for (usize i = 0; i < pool->ht.entries.cap; i++) {
        scc_hashtable_entry_t *entry = &scc_vec_at(pool->ht.entries, i);
        if (entry->state == ENTRY_ACTIVE) {
            scc_free((void *)entry->key);
        }
    }
    scc_hashtable_drop(&pool->ht);
}

void scc_strpool_foreach(scc_strpool_t *pool, scc_strpool_iter_fn iter_func,
                         void *context) {
    scc_hashtable_foreach(&pool->ht, (scc_hashtable_iter_fn)iter_func, context);
}
