#include <frame_alloc.h>
#include <scc_utils.h>
#include <type_manager.h>

static const int WIN64_DEFAULT_ALIGN = 8;
static const int WIN64_STACK_ALIGN = 16;

typedef struct {
    int size;
    int align;
    int slot_id;
    int offset; // 最终计算的偏移（负值）
} win64_slot_t;

typedef SCC_VEC(win64_slot_t) win64_slot_vec_t;

typedef struct {
    scc_frame_alloc_ops_t base;
    scc_ir_func_t *func;
    win64_slot_vec_t slots;       // 所有已分配的槽位
    scc_hashtable_t offset_cache; // slot_id -> offset
    int stack_size;               // 最终对齐后的栈帧大小
    int finalized;                // 是否已调用 finalize
} win64_alloc_t;

/* ---------- 辅助函数 ---------- */
static u32 hash_ptr(const void *key) { return (u32)(uintptr_t)key; }

static int cmp_ptr(const void *a, const void *b) {
    return (uintptr_t)a != (uintptr_t)b;
}

/* ---------- 槽位分配 ---------- */
static int win64_alloc_slot_common(win64_alloc_t *self, int size, int align) {
    if (self->finalized) {
        Panic("frame_alloc: cannot allocate after finalize");
    }
    win64_slot_t slot;
    slot.size = (size <= 0) ? WIN64_DEFAULT_ALIGN : size;
    slot.align = (align <= 0) ? WIN64_DEFAULT_ALIGN : align;
    // 对齐不能小于自然对齐
    if (slot.align < 1)
        slot.align = 1;
    slot.slot_id = (int)scc_vec_size(self->slots);
    slot.offset = 0; // 暂未计算
    scc_vec_push(self->slots, slot);
    return slot.slot_id;
}

static int win64_alloc_spill_slot(scc_frame_alloc_ops_t *ops, int size,
                                  int align) {
    win64_alloc_t *self = (win64_alloc_t *)ops;
    return win64_alloc_slot_common(self, size, align);
}

static int win64_alloc_local_slot(scc_frame_alloc_ops_t *ops, int size,
                                  int align, const char *name) {
    (void)name; // 本实现不记录名称
    return win64_alloc_spill_slot(ops, size, align);
}

/* ---------- 最终布局计算 ---------- */
static void win64_finalize(scc_frame_alloc_ops_t *ops) {
    win64_alloc_t *self = (win64_alloc_t *)ops;
    if (self->finalized)
        return;

    int current_offset = -WIN64_DEFAULT_ALIGN; // 从 -8 开始

    for (usize i = 0; i < scc_vec_size(self->slots); i++) {
        win64_slot_t *slot = &scc_vec_at(self->slots, i);
        int align = slot->align;

        // 向下对齐到 align 的倍数（current_offset 为负数）
        int rem = ((-current_offset) % align);
        if (rem != 0) {
            current_offset -= (align - rem);
        }

        slot->offset = current_offset;
        scc_hashtable_set(&self->offset_cache, (void *)(intptr_t)slot->slot_id,
                          (void *)(intptr_t)slot->offset);

        current_offset -= slot->size;
    }

    int total_size = -current_offset + 32; // 加上影子空间
    // 16 字节栈对齐
    int aligned =
        (total_size + WIN64_STACK_ALIGN - 1) & ~(WIN64_STACK_ALIGN - 1);
    self->stack_size = aligned;
    self->finalized = 1;
}

static int win64_get_slot_offset(scc_frame_alloc_ops_t *ops, int slot_id) {
    win64_alloc_t *self = (win64_alloc_t *)ops;
    if (!self->finalized) {
        Panic("frame_alloc: get_slot_offset before finalize");
    }
    void *offset =
        scc_hashtable_get(&self->offset_cache, (void *)(intptr_t)slot_id);
    if (!offset) {
        Panic("frame_alloc: invalid slot_id %d", slot_id);
    }
    return (int)(intptr_t)offset;
}

static int win64_get_frame_size(scc_frame_alloc_ops_t *ops) {
    win64_alloc_t *self = (win64_alloc_t *)ops;
    if (!self->finalized) {
        Panic("frame_alloc: get_frame_size before finalize");
    }
    return self->stack_size;
}

/* ---------- 析构 ---------- */
static int win64_drop(scc_frame_alloc_ops_t *ops) {
    win64_alloc_t *self = (win64_alloc_t *)ops;
    scc_vec_free(self->slots);
    scc_hashtable_drop(&self->offset_cache);
    scc_free(self);
    return 0;
}

/* ---------- 构造函数 ---------- */
scc_frame_alloc_ops_t *scc_frame_alloc_win64_new(scc_ir_func_t *func) {
    win64_alloc_t *self = scc_malloc(sizeof(win64_alloc_t));
    scc_memset(self, 0, sizeof(*self));

    self->base.alloc_spill_slot = win64_alloc_spill_slot;
    self->base.alloc_local_slot = win64_alloc_local_slot;
    self->base.finalize = win64_finalize;
    self->base.get_slot_offset = win64_get_slot_offset;
    self->base.get_frame_size = win64_get_frame_size;
    self->base.drop = win64_drop;

    self->func = func;
    self->finalized = 0;
    self->stack_size = 0;

    scc_vec_init(self->slots);
    scc_hashtable_init(&self->offset_cache, hash_ptr, cmp_ptr);

    return &self->base;
}

/* 提供一个全局的 ops 模板（可选，便于外部使用） */
static const scc_frame_alloc_ops_t win64_ops_template = {
    .new = scc_frame_alloc_win64_new,
    .drop = win64_drop,
    .alloc_spill_slot = win64_alloc_spill_slot,
    .alloc_local_slot = win64_alloc_local_slot,
    .finalize = win64_finalize,
    .get_slot_offset = win64_get_slot_offset,
    .get_frame_size = win64_get_frame_size,
};

const scc_frame_alloc_ops_t *scc_frame_alloc_win64_ops(void) {
    return &win64_ops_template;
}
