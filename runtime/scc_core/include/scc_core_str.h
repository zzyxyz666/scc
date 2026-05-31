#ifndef __SCC_CORE_STR_H__
#define __SCC_CORE_STR_H__

#include "scc_core_impl.h"
#include "scc_core_log.h"
#include "scc_core_mem.h"
#include "scc_core_type.h"

/**
 * @brief 动态字符串结构体
 * @attention 创建的字符串对象需要使用 scc_cstring_free 释放
 */
typedef struct scc_str {
    usize size; /**< 字符串当前大小（包括结尾的'\0'）*/
    usize cap;  /**< 分配的容量 */
    char *data; /**< 实际存储数据的指针 */
} scc_str_t;

/**
 * @brief 创建一个新的空动态字符串对象
 *
 * @return cstring_t 初始化后的对象
 */
static inline scc_str_t scc_str_empty(void) {
    return (scc_str_t){.data = nullptr, .size = 0, .cap = 0};
}

static inline void scc_str_init(scc_str_t *string) {
    Assert(string != nullptr);
    string->data = nullptr;
    string->size = 0;
    string->cap = 0;
}

/**
 * @brief 从 C 风格字符串创建一个动态字符串副本
 *
 * @param s 输入的 C 风格字符串
 * @return cstring_t 新建对象，包含输入字符串的副本
 */
static inline scc_str_t scc_str_from_cstr(const char *s) {
    if (s == nullptr) {
        return scc_str_empty();
    }

    usize len = 0;
    const char *p = s;
    while (*p++)
        len++;

    char *data = (char *)scc_malloc(len + 1);
    Assert(data != nullptr);
    scc_memcpy(data, s, len);
    data[len] = '\0';

    return (scc_str_t){.size = len + 1, .cap = len + 1, .data = data};
}

static inline scc_str_t scc_str_copy(const scc_str_t *s) {
    return scc_str_from_cstr(s->data);
}

/**
 * @brief 释放动态字符串占用的内存资源
 *
 * @param str 要被释放的字符串指针
 */
static inline void scc_str_drop(scc_str_t *str) {
    if (str == nullptr) {
        return;
    }
    if (str->data != nullptr) {
        scc_free(str->data);
        str->data = nullptr;
    }
    str->size = 0;
    str->cap = 0;
}

/**
 * @brief 向动态字符串末尾追加一段 C 风格字符串
 *
 * @param str 目标动态字符串指针
 * @param data 要追加的 C 字符串指针
 * @param len 要追加的 C 字符串长度
 */
static inline void scc_str_append_cstr(scc_str_t *str, const char *data,
                                       usize len) {
    if (str == nullptr || data == nullptr || len == 0) {
        return;
    }

    if (str->cap == 0) {
        // add '\0' to str
        str->size = 1;
    }

    // 如果需要扩容
    if (str->size + len > str->cap) {
        usize new_cap = str->cap;
        while (new_cap < str->size + len) {
            if (new_cap == 0) {
                new_cap = str->size + len;
                break;
            } else {
                new_cap *= 2;
            }
            // FIXME 处理溢出情况
        }

        char *new_data = (char *)scc_realloc(str->data, new_cap);
        Assert(new_data != nullptr);

        str->data = new_data;
        str->cap = new_cap;
    }

    scc_memcpy(str->data + str->size - 1, data, len);
    str->size += len;
    Assert(str->data != nullptr);
    str->data[str->size - 1] = '\0'; // 保证 C 字符串兼容性
}

/**
 * @brief 向动态字符串末尾追加另一个动态字符串
 *
 * @param str 目标动态字符串指针
 * @param other 要追加的动态字符串指针
 */
static inline void scc_str_append(scc_str_t *str, const scc_str_t *other) {
    scc_str_append_cstr(str, other->data, other->size - 1);
}

#ifndef __SCC_PURE_LIB__
#include "scc_core_impl.h"
static inline void scc_str_append_fmt(scc_str_t *str, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    usize needed = scc_vsnprintf(nullptr, 0, fmt, args);
    va_end(args);
    if (needed == 0)
        return;

    // 确保容量足够（需要额外空间给 '\0'）
    if (str->size + needed + 1 > str->cap) {
        usize new_cap = str->cap;
        while (new_cap < str->size + needed + 1) {
            new_cap = new_cap ? new_cap * 2 : (needed + 16);
        }
        char *new_data = (char *)scc_realloc(str->data, new_cap);
        Assert(new_data != nullptr);
        str->data = new_data;
        str->cap = new_cap;
    }

    va_start(args, fmt);
    scc_vsnprintf(str->data + str->size - 1, needed + 1, fmt, args);
    va_end(args);
    str->size += needed;
    // 确保结尾 '\0'（scc_vsnprintf 已添加）
}
#endif

/**
 * @brief 向动态字符串末尾追加一个字符
 *
 * @param str 目标动态字符串指针
 * @param ch 要追加的字符
 */
static inline void scc_str_append_ch(scc_str_t *str, char ch) {
    scc_str_append_cstr(str, &ch, 1);
}

/**
 * @brief 获取动态字符串的实际内容长度 不包括结尾的'\0'
 *
 * @param str 动态字符串指针
 * @return usize 字符串实际长度
 */
static inline usize scc_str_len(const scc_str_t *str) {
    if (str == nullptr) {
        return 0;
    }
    if (str->size == 0) {
        return 0;
    }
    return str->size - 1;
}

/**
 * @brief 判断动态字符串是否为空
 *
 * @param str 动态字符串指针
 * @return cbool
 */
static inline cbool scc_str_is_empty(const scc_str_t *str) {
    return str == nullptr || str->size == 0;
}

/**
 * @brief 清空动态字符串内容但保留已分配的内存空间
 *
 * @param str 动态字符串指针
 */
static inline void scc_str_clear(scc_str_t *str) {
    if (str) {
        str->size = 1;
        if (str->data) {
            str->data[0] = '\0';
        }
    }
}

/**
 * @brief 将动态字符串转换为 C 风格字符串
 *
 * @param str 动态字符串指针
 * @return char* 返回指向内部缓冲区的 C 风格字符串指针
 */
static inline char *scc_str_as_cstr(const scc_str_t *str) {
    if (str == nullptr || str->data == nullptr) {
        return nullptr;
    }
    return str->data;
}

static inline int scc_str_equal(const scc_str_t *str1, const scc_str_t *str2) {
    return scc_strcmp(scc_str_as_cstr(str1), scc_str_as_cstr(str2));
}

static inline char *scc_str_move_cstr(scc_str_t *str) {
    if (str == nullptr || str->data == nullptr) {
        return nullptr;
    }
    char *ret = str->data;
    str->data = nullptr;
    str->cap = 0;
    str->size = 0;
    return ret;
}

static inline scc_str_t scc_str_move(scc_str_t *str) {
    if (str == nullptr || str->data == nullptr) {
        return scc_str_empty();
    }
    scc_str_t result = *str;
    str->data = nullptr;
    str->cap = 0;
    str->size = 0;
    return result;
}

#endif /* __SCC_CORE_STR_H__ */
