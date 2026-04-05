#ifndef __SCC_CORE_RING_H__
#define __SCC_CORE_RING_H__

#include <scc_core.h>

/**
 * @def SCC_RING(type)
 * @brief 声明环形缓冲区结构体
 * @param type 存储的元素类型
 *
 * 生成包含以下字段的结构体：
 *   - data: 元素数组
 *   - cap: 容量
 *   - head: 已消费的逻辑索引
 *   - probe: 预览索引
 *   - tail: 已填充的逻辑末尾索引
 *   - fill: 填充回调函数 (当需要新元素时调用) 返回true表示成功
 */
#define SCC_RING(type)                                                         \
    struct {                                                                   \
        type *data;                                                            \
        usize cap;                                                             \
        usize head;                                                            \
        usize probe;                                                           \
        usize tail;                                                            \
        cbool (*fill)(type * out, void *userdata);                             \
        void *userdata;                                                        \
    }

// ==================== 内部辅助宏 (不直接使用)  ====================

#define _scc_ring_phys(ring, idx) ((idx) % (ring).cap)
#define _scc_ring_cap(ring) ((ring).cap)
#define _scc_ring_head(ring) ((ring).head)
#define _scc_ring_probe(ring) ((ring).probe)
#define _scc_ring_tail(ring) ((ring).tail)
#define _scc_ring_size(ring) ((ring).tail - (ring).head)
#define _scc_ring_empty(ring) ((ring).head == (ring).tail)

/**
 * @brief 确保 probe 位置有数据可用 (尝试填充)
 * @param ring 环形缓冲区变量
 * @param ok   变量名 (如 int ok_flag) ，宏会将其设置为 true 或 false
 */
#define _scc_ring_ensure(ring, ok)                                             \
    do {                                                                       \
        ok = 1;                                                                \
        if ((ring).probe < (ring).tail)                                        \
            break;                                                             \
        /* probe == tail，需要填充新元素 */                                    \
        if (!(ring).fill) {                                                    \
            ok = 0;                                                            \
            break;                                                             \
        }                                                                      \
        if ((ring).tail - (ring).head >= (ring).cap) {                         \
            ok = 0; /* 缓冲区满，无法填充 */                                   \
            break;                                                             \
        }                                                                      \
        usize phys_tail = _scc_ring_phys(ring, (ring).tail);                   \
        if ((ring).fill == nullptr ||                                          \
            !(ring).fill(&((ring).data[phys_tail]), (ring).userdata)) {        \
            ok = 0;                                                            \
            break;                                                             \
        }                                                                      \
        (ring).tail++;                                                         \
    } while (0)

/**
 * @brief 环形缓冲区核心操作模板
 * @param ring 环形缓冲区变量
 * @param ok   状态输出变量
 * @param op   具体操作代码块（可包含多条语句）
 *
 * 封装了以下公共逻辑：
 * 1. 确保缓冲区有数据可用
 * 2. 检查probe是否越界
 * 3. 计算物理索引
 * 4. 执行具体操作
 */
#define _SCC_RING_OP(ring, ok, op)                                             \
    do {                                                                       \
        _scc_ring_ensure(ring, ok);                                            \
        if (!(ok))                                                             \
            break;                                                             \
        if ((ring).probe >= (ring).tail) {                                     \
            ok = 0;                                                            \
            break;                                                             \
        }                                                                      \
        usize _phys = _scc_ring_phys(ring, (ring).probe);                      \
        (void)_phys;                                                           \
        op;                                                                    \
    } while (0)

// ==================== 用户操作宏 ====================

/**
 * @brief 初始化环形缓冲区
 * @param ring 环形缓冲区变量
 * @param cap  容量
 * @param fill_func 填充回调函数 (可传 nullptr) 返回true表示成功
 *
 * 内存分配失败由 scc_malloc 内部处理 (如 LOG_FATAL)
 */
#define scc_ring_init(ring, _cap, fill_func, _userdata)                        \
    do {                                                                       \
        (ring).data =                                                          \
            (_cap) != 0 ? scc_malloc((_cap) * sizeof(*(ring).data)) : nullptr; \
        (ring).cap = (_cap);                                                   \
        (ring).head = 0;                                                       \
        (ring).probe = 0;                                                      \
        (ring).tail = 0;                                                       \
        (ring).fill = (fill_func);                                             \
        (ring).userdata = (_userdata);                                         \
    } while (0)

#define scc_ring_by_buffer(ring, buffer, size)                                 \
    do {                                                                       \
        (ring).data = (buffer);                                                \
        (ring).cap = (size);                                                   \
        (ring).head = 0;                                                       \
        (ring).probe = 0;                                                      \
        (ring).tail = (size);                                                  \
        (ring).fill = nullptr;                                                 \
        (ring).userdata = nullptr;                                             \
    } while (0)

/**
 * @brief 释放环形缓冲区内存
 * @param ring 环形缓冲区变量
 */
#define scc_ring_free(ring)                                                    \
    do {                                                                       \
        scc_free((ring).data);                                                 \
        (ring).data = nullptr;                                                 \
        (ring).cap = (ring).head = (ring).probe = (ring).tail = 0;             \
    } while (0)

/**
 * @brief 预览 probe 位置的元素 (不移动 probe)
 * @param ring 环形缓冲区变量
 * @param val  变量名，用于接收元素值 (例如 int ch)
 * @param ok   变量名，用于接收成功状态 (cbool 类型)
 */
#define scc_ring_peek(ring, val, ok)                                           \
    _SCC_RING_OP(ring, ok, val = (ring).data[_phys])

/**
 * @brief 预览 probe 位置的引用 (不移动 probe)
 * @param ring 环形缓冲区变量
 * @param val_ref 引用变量接收地址
 * @param ok   变量名，用于接收成功状态
 */
#define scc_ring_unsafe_peek_ref(ring, val_ref, ok)                            \
    _SCC_RING_OP(ring, ok, val_ref = &((ring).data[_phys]))

/**
 * @brief 获取 probe 位置的元素，并将 probe 前进一步
 * @param ring 环形缓冲区变量
 * @param val  变量名，用于接收元素值 (例如 int ch)
 * @param ok   变量名，用于接收成功状态 (cbool 类型)
 */
#define scc_ring_next(ring, val, ok)                                           \
    _SCC_RING_OP(ring, ok, val = (ring).data[_phys]; (ring).probe++)

/**
 * @brief 获取 probe 位置的引用，并将 probe 前进一步
 * @param ring 环形缓冲区变量
 * @param val  引用变量接收地址
 * @param ok   变量名，用于接收成功状态
 */
#define scc_ring_unsafe_next_ref(ring, val, ok)                                \
    _SCC_RING_OP(ring, ok, val = &((ring).data[_phys]); (ring).probe++)

/**
 * @brief 获取元素并消费(移动 probe 和 head)
 * @param ring 环形缓冲区变量
 * @param val  变量名，用于接收元素值
 * @param ok   变量名，用于接收成功状态
 */
#define scc_ring_next_consume(ring, val, ok)                                   \
    _SCC_RING_OP(ring, ok, val = (ring).data[_phys]; (ring).probe++;           \
                 (ring).head = (ring).probe)

#define scc_ring_unsafe_pure_next_consume(ring)                                \
    _SCC_RING_OP(ring, ok, (ring).probe++; (ring).head = (ring).probe)

/**
 * @brief 获取元素并消费(移动 probe 和 head)
 * @param ring 环形缓冲区变量
 * @param val  变量名，用于接收元素值
 * @param ok   变量名，用于接收成功状态
 */
#define scc_ring_unsafe_next_ref_consume(ring, val, ok)                        \
    _SCC_RING_OP(ring, ok, val = &((ring).data[_phys]); (ring).probe++;        \
                 (ring).head = (ring).probe)

#define scc_ring_not_eof(ring, ok) _SCC_RING_OP(ring, ok, )

/**
 * @brief 将 probe 后退一步 (不能低于 head)
 * @param ring 环形缓冲区变量
 * @param ok   变量名，用于接收成功状态 (cbool 类型)
 */
#define scc_ring_back(ring, ok)                                                \
    do {                                                                       \
        if ((ring).probe > (ring).head) {                                      \
            (ring).probe--;                                                    \
            ok = 1;                                                            \
        } else {                                                               \
            ok = 0;                                                            \
        }                                                                      \
    } while (0)

/**
 * @brief 将 probe 重置为 head
 * @param ring 环形缓冲区变量
 */
#define scc_ring_reset(ring) ((ring).probe = (ring).head)

/**
 * @brief 将 head 移动到 probe 位置，标记 probe 之前的元素为已消费
 * @param ring 环形缓冲区变量
 */
#define scc_ring_consume(ring) ((ring).head = (ring).probe)

/**
 * @brief 返回 probe 到 tail 之间的元素个数 (可预览数量)
 * @param ring 环形缓冲区变量
 * @return 可预览元素个数
 */
#define scc_ring_available(ring) ((ring).tail - (ring).probe)

#endif /* __SCC_CORE_RING_H__ */
