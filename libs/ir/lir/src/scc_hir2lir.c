/**
 * @file scc_hir2lir.c
 * @brief 将高级 IR (scc_ir) 降级为低层 LIR (scc_lir)
 */
#include <scc_lir_log.h>

#include <scc_hashtable.h>
#include <scc_hir2lir.h>
#include <scc_hir_layout.h>

/* ---------- 转换上下文 ---------- */
typedef struct {
    scc_hir_module_t *hir_module;
    scc_lir_module_t *lir_module;

    scc_lir_func_t *current_func;
    scc_lir_instr_vec_t instrs;

    scc_hashtable_t value_to_vreg; // ir_value_ref_t -> unsigned int vreg
    scc_hashtable_t func_decl_map; // ir_func_ref_t -> const char* (用于调用)
} ir2lir_ctx_t;

static void ir2lir_ctx_init(ir2lir_ctx_t *ctx, scc_lir_module_t *lir_module,
                            scc_hir_module_t *hir_module) {
    ctx->hir_module = hir_module;
    ctx->lir_module = lir_module;
    scc_hashtable_usize_init(&ctx->value_to_vreg);
    scc_hashtable_usize_init(&ctx->func_decl_map);
}

static void ir2lir_ctx_drop(ir2lir_ctx_t *ctx) {
    // FIXME memory leak
    scc_hashtable_drop(&ctx->value_to_vreg);
    scc_hashtable_drop(&ctx->func_decl_map);
}

static scc_lir_val_t ir_value_to_lir_operand(ir2lir_ctx_t *ctx,
                                             scc_hir_value_ref_t val_ref);
static void translate_hir_value(ir2lir_ctx_t *ctx, scc_hir_value_t *value,
                                scc_hir_value_ref_t value_ref);

static void ir_type_to_lir_size_ext(scc_hir_module_t *mod,
                                    scc_hir_type_ref_t type_ref, u8 *out_size,
                                    scc_lir_ext_t *out_ext) {
    scc_hir_type_t *type = scc_hir_module_get_type(mod, type_ref);
    if (!type) {
        *out_size = 0;
        *out_ext = SCC_LIR_EXT_NONE;
        return;
    }
    switch (type->tag) {
    case SCC_HIR_TYPE_i8:
        *out_size = SCC_LIR_SIZE_8;
        *out_ext = SCC_LIR_EXT_SEXT;
        break;
    case SCC_HIR_TYPE_u8:
        *out_size = SCC_LIR_SIZE_8;
        *out_ext = SCC_LIR_EXT_ZEXT;
        break;
    case SCC_HIR_TYPE_i16:
        *out_size = SCC_LIR_SIZE_16;
        *out_ext = SCC_LIR_EXT_SEXT;
        break;
    case SCC_HIR_TYPE_u16:
        *out_size = SCC_LIR_SIZE_16;
        *out_ext = SCC_LIR_EXT_ZEXT;
        break;
    case SCC_HIR_TYPE_i32:
        *out_size = SCC_LIR_SIZE_32;
        *out_ext = SCC_LIR_EXT_SEXT;
        break;
    case SCC_HIR_TYPE_u32:
        *out_size = SCC_LIR_SIZE_32;
        *out_ext = SCC_LIR_EXT_ZEXT;
        break;
    case SCC_HIR_TYPE_i64:
        *out_size = SCC_LIR_SIZE_64;
        *out_ext = SCC_LIR_EXT_SEXT;
        break;
    case SCC_HIR_TYPE_u64:
        *out_size = SCC_LIR_SIZE_64;
        *out_ext = SCC_LIR_EXT_ZEXT;
        break;
    case SCC_HIR_TYPE_f32:
        *out_size = SCC_LIR_SIZE_32;
        *out_ext = SCC_LIR_EXT_FLOAT;
        break;
    case SCC_HIR_TYPE_f64:
        *out_size = SCC_LIR_SIZE_64;
        *out_ext = SCC_LIR_EXT_FLOAT;
        break;
    case SCC_HIR_TYPE_ARRAY:
    case SCC_HIR_TYPE_PTR:
        *out_size = SCC_LIR_SIZE_64;
        *out_ext = SCC_LIR_EXT_NONE;
        break;
    case SCC_HIR_TYPE_void:
        *out_size = 0;
        *out_ext = SCC_LIR_EXT_NONE;
        break;
    case SCC_HIR_TYPE_STRUCT:
    case SCC_HIR_TYPE_UNION:
        *out_size = (u8)scc_hir_module_type_size(mod, type_ref);
        *out_ext = SCC_LIR_EXT_NONE;
        break;
    default:
        Panic("unsupported IR type in lowering at %d", type->tag);
    }
}

static inline void scc_lir_builder_add_instr(ir2lir_ctx_t *ctx,
                                             scc_lir_instr_t *instr) {
    scc_vec_push(ctx->instrs, *instr);
}

// 获取或创建 IR 值对应的虚拟寄存器
static int get_vreg_for_value(ir2lir_ctx_t *ctx, scc_hir_value_ref_t val_ref) {
    void *found =
        scc_hashtable_get(&ctx->value_to_vreg, (void *)(usize)val_ref);
    if (found)
        return (int)(usize)found;

    int vreg = ++(SCC_LIR_FUNC_META(ctx->current_func)->vregs_count);
    Assert(vreg != 0);
    scc_hashtable_set(&ctx->value_to_vreg, (void *)(usize)val_ref,
                      (void *)(usize)vreg);
    return vreg;
}

// 获取 LIR 操作数：若为常量/全局符号则直接构造，否则返回对应 vreg
static scc_lir_val_t ir_value_to_lir_operand(ir2lir_ctx_t *ctx,
                                             scc_hir_value_ref_t val_ref) {
    scc_hir_value_t *val = scc_hir_module_get_value(ctx->hir_module, val_ref);
    Assert(val != nullptr);

    switch (val->tag) {
    case SCC_HIR_VALUE_TAG_INTEGER: {
        return SCC_LIR_IMM(val->data.integer);
    }
    case SCC_HIR_VALUE_TAG_DECIMAL: {
        TODO();
    }
    case SCC_HIR_VALUE_TAG_GLOBAL_ALLOC: {
        // 全局变量地址作为符号
        return SCC_LIR_SYMBOL(val->name);
    }
    case SCC_HIR_VALUE_TAG_FUNC_ARG_REF: {
        // 函数参数：预先已分配 vreg
        return SCC_LIR_ARG(val->data.arg_ref.idx);
    }
    case SCC_HIR_VALUE_TAG_NULLPTR: {
        scc_ap_t ap;
        ap.data.digit = 0;
        ap.capacity = -1;
        return SCC_LIR_IMM(ap);
    }
    default: {
        // 其他所有产生值的指令：确保其指令已生成，然后返回 vreg
        // 注意：这里可能会递归调用 translate_ir_value，因此需要先检查是否已翻译
        void *found =
            scc_hashtable_get(&ctx->value_to_vreg, (void *)(uintptr_t)val_ref);
        if (!found) {
            translate_hir_value(ctx, val, val_ref);
        }
        unsigned int vreg = (unsigned int)(uintptr_t)scc_hashtable_get(
            &ctx->value_to_vreg, (void *)(uintptr_t)val_ref);
        return SCC_LIR_VREG(vreg);
    }
    }
}

static scc_lir_cond_t map_cmp_cond(scc_hir_op_type_t op, cbool is_float) {
    if (is_float) {
        switch (op) {
        case SCC_HIR_OP_EQ:
            return SCC_LIR_COND_FEQ;
        case SCC_HIR_OP_NEQ:
            return SCC_LIR_COND_FNE;
        case SCC_HIR_OP_LT:
            return SCC_LIR_COND_FLT;
        case SCC_HIR_OP_LE:
            return SCC_LIR_COND_FLE;
        case SCC_HIR_OP_GT:
            return SCC_LIR_COND_FGT;
        case SCC_HIR_OP_GE:
            return SCC_LIR_COND_FGE;
        default:
            Panic("invalid float cmp");
        }
    } else {
        switch (op) {
        case SCC_HIR_OP_EQ:
            return SCC_LIR_COND_EQ;
        case SCC_HIR_OP_NEQ:
            return SCC_LIR_COND_NE;
        case SCC_HIR_OP_LT:
            return SCC_LIR_COND_SLT;
        case SCC_HIR_OP_LE:
            return SCC_LIR_COND_SLE;
        case SCC_HIR_OP_GT:
            return SCC_LIR_COND_SGT;
        case SCC_HIR_OP_GE:
            return SCC_LIR_COND_SGE;
        case SCC_HIR_OP_ULT:
            return SCC_LIR_COND_ULT;
        case SCC_HIR_OP_ULE:
            return SCC_LIR_COND_ULE;
        case SCC_HIR_OP_UGT:
            return SCC_LIR_COND_UGT;
        case SCC_HIR_OP_UGE:
            return SCC_LIR_COND_UGE;
        default:
            Panic("invalid int cmp");
        }
    }
    return SCC_LIR_COND_EQ;
}

static scc_lir_op_t map_binop(scc_hir_op_type_t op, cbool is_float) {
    switch (op) {
    case SCC_HIR_OP_EMPTY:
        return SCC_LIR_NOP;
    /// Not equal to.
    case SCC_HIR_OP_NEQ:
    /// Equal to.
    case SCC_HIR_OP_EQ:
    /// Greater than.
    case SCC_HIR_OP_GT:
    /// Less than.
    case SCC_HIR_OP_LT:
    /// Greater than or equal to.
    case SCC_HIR_OP_GE:
    /// Less than or equal to.
    case SCC_HIR_OP_LE:
    /// Unsigned greater than.
    case SCC_HIR_OP_UGT:
    /// Unsigned less than.
    case SCC_HIR_OP_ULT:
    /// Unsigned greater than or equal to.
    case SCC_HIR_OP_UGE:
    /// Unsigned less than or equal to.
    case SCC_HIR_OP_ULE:
        return SCC_LIR_CMP;
    /// Bitwise AND.
    case SCC_HIR_OP_AND:
        return SCC_LIR_AND;
    /// Bitwise OR.
    case SCC_HIR_OP_OR:
        return SCC_LIR_OR;
    /// Bitwise XOR.
    case SCC_HIR_OP_XOR:
        return SCC_LIR_XOR;
    /// Bitwise NOT.
    case SCC_HIR_OP_NOT:
        return SCC_LIR_NOT;
    /// Shift left logical.
    case SCC_HIR_OP_SHL:
        return SCC_LIR_SHL;
    /// Shift right logical.
    case SCC_HIR_OP_SHR:
        return SCC_LIR_SHR;
    /// Shift right arithmetic.
    case SCC_HIR_OP_SAR:
        return SCC_LIR_SAR;
    default:
        break;
    }
    if (is_float) {
        switch (op) {
        case SCC_HIR_OP_ADD:
            return SCC_LIR_FADD;
        case SCC_HIR_OP_SUB:
            return SCC_LIR_FSUB;
        case SCC_HIR_OP_MUL:
            return SCC_LIR_FMUL;
        case SCC_HIR_OP_DIV:
            return SCC_LIR_FDIV;
        case SCC_HIR_OP_MOD:
            TODO();
            return SCC_LIR_FNEG;
        default:
            Panic("unsupported float binop");
        }
    } else {
        switch (op) {
        case SCC_HIR_OP_ADD:
            return SCC_LIR_ADD;
        case SCC_HIR_OP_SUB:
            return SCC_LIR_SUB;
        case SCC_HIR_OP_MUL:
            return SCC_LIR_MUL;
        case SCC_HIR_OP_DIV:
            return SCC_LIR_DIV_S;
        case SCC_HIR_OP_MOD:
            return SCC_LIR_REM_S;
        default:
            Panic("unsupported binop");
        }
    }
    return SCC_LIR_NOP;
}

// 确保操作数是一个虚拟寄存器，如果不是则生成 MOV 并返回新 VREG 编号
static int ensure_vreg(ir2lir_ctx_t *ctx, scc_lir_val_t *val) {
    if (val->kind == SCC_LIR_INSTR_KIND_VREG) {
        return val->data.reg;
    }
    // 分配新的虚拟寄存器
    int new_vreg = ++(SCC_LIR_FUNC_META(ctx->current_func)->vregs_count);
    scc_lir_instr_t mov = {.op = SCC_LIR_MOV,
                           .size_bits = SCC_LIR_SIZE_64, // 地址宽度
                           .to = SCC_LIR_VREG(new_vreg),
                           .arg0 = *val};
    scc_lir_builder_add_instr(ctx, &mov);
    // 将原操作数替换为 VREG，避免重复转换
    val->kind = SCC_LIR_INSTR_KIND_VREG;
    val->data.reg = new_vreg;
    return new_vreg;
}

static void translate_hir_value(ir2lir_ctx_t *ctx, scc_hir_value_t *value,
                                scc_hir_value_ref_t value_ref) {
    // 防止重复翻译
    if (scc_hashtable_get(&ctx->value_to_vreg, (void *)(uintptr_t)value_ref))
        return;

    LOG_TRACE("translate val_ref=%zu tag=%d", (size_t)value_ref, value->tag);
    u8 size_bits = 0;
    scc_lir_ext_t ext = SCC_LIR_EXT_NONE;
    ir_type_to_lir_size_ext(ctx->hir_module, value->type, &size_bits, &ext);
    scc_hir_type_t *ty = scc_hir_module_get_type(ctx->hir_module, value->type);
    bool is_float = (ext == SCC_LIR_EXT_FLOAT);

    int dst_vreg = get_vreg_for_value(ctx, value_ref);

    switch (value->tag) {
    case SCC_HIR_VALUE_TAG_OP: {
        scc_lir_val_t lhs = ir_value_to_lir_operand(ctx, value->data.op.lhs);
        scc_lir_val_t rhs = SCC_LIR_NONE();
        if (value->data.op.rhs != SCC_HIR_REF_nullptr) {
            rhs = ir_value_to_lir_operand(ctx, value->data.op.rhs);
        }
        scc_lir_op_t op = map_binop(value->data.op.op, is_float);

        scc_lir_instr_t instr = {
            .op = op,
            .size_bits = size_bits,
            .ext = ext,
            .to = SCC_LIR_VREG(dst_vreg),
            .arg0 = lhs,
            .arg1 = rhs,
        };
        if (op == SCC_LIR_CMP) {
            instr.metadata.cond = map_cmp_cond(value->data.op.op, is_float);
        }
        scc_lir_builder_add_instr(ctx, &instr);
    } break;
    case SCC_HIR_VALUE_TAG_LOAD: {
        scc_lir_val_t addr =
            ir_value_to_lir_operand(ctx, value->data.load.target);
        scc_lir_instr_t instr = {.op = SCC_LIR_LOAD,
                                 .size_bits = size_bits,
                                 .ext = ext,
                                 .to = SCC_LIR_VREG(dst_vreg),
                                 .arg0 = addr};
        scc_lir_builder_add_instr(ctx, &instr);
    } break;
    case SCC_HIR_VALUE_TAG_STORE: {
        scc_lir_val_t data =
            ir_value_to_lir_operand(ctx, value->data.store.value);
        scc_lir_val_t addr =
            ir_value_to_lir_operand(ctx, value->data.store.target);
        /* 修复: 使用目标指针的元素类型确定 store 宽度而非源值类型 */
        scc_hir_type_t *ptr_type = scc_hir_module_get_type_by_value(
            ctx->hir_module, value->data.store.target);
        scc_hir_type_ref_t store_type = value->data.store.value;
        if (ptr_type && ptr_type->tag == SCC_HIR_TYPE_PTR) {
            store_type = ptr_type->data.pointer.base;
        }
        ir_type_to_lir_size_ext(ctx->hir_module, store_type, &size_bits, &ext);
        scc_lir_instr_t instr = {.op = SCC_LIR_STORE,
                                 .ext = ext,
                                 .size_bits = size_bits,
                                 .arg0 = data,
                                 .arg1 = addr};
        scc_lir_builder_add_instr(ctx, &instr);
    } break;
    case SCC_HIR_VALUE_TAG_GET_ELEM_PTR: {
        scc_lir_val_t base =
            ir_value_to_lir_operand(ctx, value->data.get_elem_ptr.src_addr);
        scc_lir_val_t index =
            ir_value_to_lir_operand(ctx, value->data.get_elem_ptr.index);

        // 获取 src_addr 的原始指针类型，判断是否为结构体字段访问
        scc_hir_type_t *src_type = scc_hir_module_get_type_by_value(
            ctx->hir_module, value->data.get_elem_ptr.src_addr);
        int scale = 0, offset = 0;

        if (src_type && src_type->tag == SCC_HIR_TYPE_PTR) {
            scc_hir_type_ref_t pointee_ref = src_type->data.pointer.base;
            scc_hir_type_t *pointee =
                scc_hir_module_get_type(ctx->hir_module, pointee_ref);
            if (pointee && (pointee->tag == SCC_HIR_TYPE_STRUCT ||
                            pointee->tag == SCC_HIR_TYPE_UNION)) {
                // 结构体/联合体字段 GEP：使用字段字节偏移
                int field_idx = 0;
                scc_hir_value_t *idx_val = scc_hir_module_get_value(
                    ctx->hir_module, value->data.get_elem_ptr.index);
                if (idx_val && idx_val->tag == SCC_HIR_VALUE_TAG_INTEGER) {
                    field_idx = (int)idx_val->data.integer.data.digit;
                }
                offset = scc_hir_field_offset(ctx->hir_module, pointee_ref,
                                              field_idx, ctx->hir_module->abi) /
                         8;
            } else if (pointee && pointee->tag == SCC_HIR_TYPE_ARRAY) {
                // 数组 GEP：index * elem_size
                scc_hir_type_ref_t elem_ref = pointee->data.array.base;
                int elem_size_bits =
                    scc_hir_module_type_size(ctx->hir_module, elem_ref);
                scale = elem_size_bits / 8;
            } else {
                // 其他类型：按元素大小缩放
                int elem_size_bits =
                    scc_hir_module_type_size(ctx->hir_module, pointee_ref);
                scale = elem_size_bits / 8;
            }
        } else if (src_type && src_type->tag == SCC_HIR_TYPE_ARRAY) {
            scc_hir_type_ref_t elem_ref = src_type->data.array.base;
            int elem_size_bits =
                scc_hir_module_type_size(ctx->hir_module, elem_ref);
            scale = elem_size_bits / 8;
        }

        int dst_vreg = get_vreg_for_value(ctx, value_ref);
        scc_lir_instr_t instr = {
            .op = SCC_LIR_LOAD_ADDR,
            .size_bits = SCC_LIR_SIZE_64,
            .to = SCC_LIR_VREG(dst_vreg),
            .arg0 = base,
            .arg1 = index,
            .metadata.addr.scale = scale,
            .metadata.addr.offset = offset,
        };
        scc_lir_builder_add_instr(ctx, &instr);
    } break;
    case SCC_HIR_VALUE_TAG_ALLOC: {
        Assert(ty != nullptr);
        int alloc_size_bits =
            scc_hir_module_type_size(ctx->hir_module, ty->data.pointer.base);
        scc_lir_instr_t instr = {.op = SCC_LIR_ALLOCA,
                                 .size_bits = SCC_LIR_SIZE_64,
                                 .to = SCC_LIR_VREG(dst_vreg),
                                 // FIXME
                                 .metadata.alloca = {alloc_size_bits, 8}};
        scc_lir_builder_add_instr(ctx, &instr);
    } break;
    case SCC_HIR_VALUE_TAG_CALL: {
        scc_hir_func_t *callee = scc_hir_module_get_func(
            ctx->hir_module, value->data.call.callee.func_ref);
        int arg_count = scc_vec_size(value->data.call.args);
        scc_lir_val_t *lir_args = scc_malloc(sizeof(scc_lir_val_t) * arg_count);
        for (int i = 0; i < arg_count; i++) {
            scc_hir_value_ref_t arg_ref = scc_vec_at(value->data.call.args, i);
            lir_args[i] = ir_value_to_lir_operand(ctx, arg_ref);
        }

        // TODO this is on windows all extern is indirect call
        // On Linux ELF all call is direct call expect using `-no-plt`
        scc_lir_symbol_t *sym =
            scc_lir_module_unsafe_lookup_symbol(ctx->lir_module, callee->name);
        Assert(sym != nullptr);
        int is_direct_call = sym->kind == SCC_CFG_SYMBOL_KIND_FUNC;
        scc_lir_instr_t instr = (scc_lir_instr_t){
            .op = is_direct_call ? SCC_LIR_CALL : SCC_LIR_CALL_INDIRECT,
            .size_bits = size_bits,
            .to = SCC_LIR_VREG(dst_vreg),
            .metadata.call = {.args = lir_args,
                              .arg_count = arg_count,
                              .ret_vreg = SCC_LIR_VREG(dst_vreg),
                              .clobber_mask = 0},
        };
        if (is_direct_call) {
            instr.metadata.call.callee_name = callee->name;
        } else {
            instr.metadata.call.callee_target = SCC_LIR_SYMBOL(callee->name);
        }
        scc_lir_builder_add_instr(ctx, &instr);
        // 注意：lir_args 内存将随指令结构体复制到基本块向量中，但
        // metadata.call.args 指针仍指向 malloc 内存，
        // 这会导致内存泄漏。实际实现中应使用 arena
        // 分配或随函数释放。此处为示例简化。
    } break;
    case SCC_HIR_VALUE_TAG_BRANCH: {
        scc_lir_val_t cond =
            ir_value_to_lir_operand(ctx, value->data.branch.cond);
        scc_lir_instr_t instr = {
            .op = SCC_LIR_BR,
            .arg0 = cond,
            .metadata.br = {value->data.branch.true_bblock,
                            value->data.branch.false_bblock}};
        scc_lir_builder_add_instr(ctx, &instr);
    } break;
    case SCC_HIR_VALUE_TAG_JUMP: {
        scc_lir_instr_t instr = {.op = SCC_LIR_JMP,
                                 .metadata.jmp_target =
                                     value->data.jump.target_bblock};
        scc_lir_builder_add_instr(ctx, &instr);
    } break;
    case SCC_HIR_VALUE_TAG_RET: {
        scc_lir_val_t ret_val;
        if (value->data.ret.ret_val != SCC_HIR_REF_nullptr) {
            ret_val = ir_value_to_lir_operand(ctx, value->data.ret.ret_val);
        } else {
            ret_val = SCC_LIR_NONE();
        }
        scc_lir_instr_t instr = {.op = SCC_LIR_RET,
                                 .metadata.ret_val = ret_val};
        scc_lir_builder_add_instr(ctx, &instr);
    } break;
    case SCC_HIR_VALUE_TAG_CONV: {
        // 类型转换：使用 LIR_EXTEND 指令实现符号/零扩展
        scc_lir_val_t src =
            ir_value_to_lir_operand(ctx, value->data.conv.operand);
        scc_lir_ext_t conv_ext = SCC_LIR_EXT_NONE;
        if (value->data.conv.conv_type == SCC_HIR_CONV_SEXT)
            conv_ext = SCC_LIR_EXT_SEXT;
        else if (value->data.conv.conv_type == SCC_HIR_CONV_ZEXT)
            conv_ext = SCC_LIR_EXT_ZEXT;
        // TRUNC 用 SCC_LIR_MOV 截断
        if (value->data.conv.conv_type == SCC_HIR_CONV_TRUNC) {
            scc_lir_instr_t instr = {.op = SCC_LIR_MOV,
                                     .size_bits = size_bits,
                                     .to = SCC_LIR_VREG(dst_vreg),
                                     .arg0 = src};
            scc_lir_builder_add_instr(ctx, &instr);
        } else {
            // 计算源类型宽度
            int from_size_bits = scc_hir_module_type_size(
                ctx->hir_module, scc_hir_module_get_value(
                                     ctx->hir_module, value->data.conv.operand)
                                     ->type);
            scc_lir_instr_t instr = {.op = SCC_LIR_EXTEND,
                                     .size_bits = size_bits,
                                     .ext = conv_ext,
                                     .to = SCC_LIR_VREG(dst_vreg),
                                     .arg0 = src,
                                     .metadata.extend.from_size_bits =
                                         from_size_bits};
            scc_lir_builder_add_instr(ctx, &instr);
        }
    } break;
    case SCC_HIR_VALUE_TAG_BUILTIN: {
        scc_hir_builtin_t *b = &value->data.builtin;
        switch (b->tag) {
        case SCC_HIR_BUILTIN_TAG_MEMCPY: {
            scc_lir_val_t dest =
                ir_value_to_lir_operand(ctx, b->func.memcpy.dest);
            scc_lir_val_t src =
                ir_value_to_lir_operand(ctx, b->func.memcpy.src);
            scc_lir_val_t len =
                ir_value_to_lir_operand(ctx, b->func.memcpy.size);
            scc_lir_instr_t instr = {.op = SCC_LIR_MEMCPY,
                                     .metadata.memcpy = {dest, src, len}};
            scc_lir_builder_add_instr(ctx, &instr);
            break;
        }
        case SCC_HIR_BUILTIN_TAG_MEMSET: {
            scc_lir_val_t dest =
                ir_value_to_lir_operand(ctx, b->func.memset.dest);
            scc_lir_val_t val =
                ir_value_to_lir_operand(ctx, b->func.memset.value);
            scc_lir_val_t len =
                ir_value_to_lir_operand(ctx, b->func.memset.size);
            scc_lir_instr_t instr = {.op = SCC_LIR_MEMSET,
                                     .metadata.memset = {dest, val, len}};
            scc_lir_builder_add_instr(ctx, &instr);
            break;
        }
        case SCC_HIR_BUILTIN_TAG_VA_START: {
            scc_lir_val_t ap =
                ir_value_to_lir_operand(ctx, b->func.va_start.ap);
            scc_lir_val_t last =
                ir_value_to_lir_operand(ctx, b->func.va_start.last);
            scc_lir_instr_t instr = {.op = SCC_LIR_VA_START,
                                     .metadata.va_start = {ap, last}};
            scc_lir_builder_add_instr(ctx, &instr);
            break;
        }
        case SCC_HIR_BUILTIN_TAG_VA_ARG: {
            // 需要从类型中获取大小和对齐以及是否为浮点
            u8 size = 0;
            scc_lir_ext_t ext = SCC_LIR_EXT_NONE;
            ir_type_to_lir_size_ext(ctx->hir_module, b->func.va_arg.type, &size,
                                    &ext);
            bool is_float = (ext == SCC_LIR_EXT_FLOAT);
            scc_lir_val_t ap = ir_value_to_lir_operand(ctx, b->func.va_arg.ap);
            scc_lir_instr_t instr = {
                .op = SCC_LIR_VA_ARG,
                .to = SCC_LIR_VREG(dst_vreg),
                .metadata.va_arg = {.ap = ap,
                                    .type_size = size,
                                    .type_align =
                                        size, // 简化，实际应查询 ABI 对齐
                                    .is_float = is_float,
                                    .to = SCC_LIR_VREG(dst_vreg)}};
            scc_lir_builder_add_instr(ctx, &instr);
            break;
        }
        case SCC_HIR_BUILTIN_TAG_VA_END: {
            scc_lir_val_t ap = ir_value_to_lir_operand(ctx, b->func.va_end.ap);
            scc_lir_instr_t instr = {.op = SCC_LIR_VA_END,
                                     .metadata.va_end = {ap}};
            scc_lir_builder_add_instr(ctx, &instr);
            break;
        }
        case SCC_HIR_BUILTIN_TAG_VA_COPY: {
            scc_lir_val_t dest =
                ir_value_to_lir_operand(ctx, b->func.va_copy.dest);
            scc_lir_val_t src =
                ir_value_to_lir_operand(ctx, b->func.va_copy.src);
            scc_lir_instr_t instr = {.op = SCC_LIR_VA_COPY,
                                     .metadata.va_copy = {dest, src}};
            scc_lir_builder_add_instr(ctx, &instr);
            break;
        }
        default:
            TODO();
        }
    } break;
    case SCC_HIR_VALUE_TAG_FUNC_ARG_REF:
    case SCC_HIR_VALUE_TAG_BLOCK_ARG_REF:
    case SCC_HIR_VALUE_TAG_INTEGER:
    case SCC_HIR_VALUE_TAG_DECIMAL:
    case SCC_HIR_VALUE_TAG_NULLPTR:
    case SCC_HIR_VALUE_TAG_ARRAY:
    case SCC_HIR_VALUE_TAG_AGGREGATE:
    case SCC_HIR_VALUE_TAG_GLOBAL_ALLOC:
        // 常量/全局值：不需要生成指令，由 ir_value_to_lir_operand 处理
        break;
    default:
        Panic("unsupported opcode %d", value->tag);
        break;
    }
}

static void translate_func(ir2lir_ctx_t *ctx, scc_hir_func_t *ir_func) {
    scc_hir_func_meta_t *func_meta = SCC_HIR_FUNC_META(ir_func);
    LOG_DEBUG("translate func '%s' (%zu bblocks)",
              ir_func->name ? ir_func->name : "?",
              scc_vec_size(ir_func->bblocks));

    scc_lir_func_meta_t *lir_func_meta =
        scc_malloc(sizeof(scc_lir_func_meta_t));
    Assert(lir_func_meta != nullptr);
    *lir_func_meta = (scc_lir_func_meta_t){
        .attr = SCC_LIR_ATTR_NONE,
        .frame_size = 0,
        .vregs_count = 0,
        .is_va_arg = func_meta->is_variadic,
    };
    scc_vec_push(ctx->lir_module->func_metas, lir_func_meta);
    ctx->current_func = ir_func;
    ir_func->meta = lir_func_meta;

    // 预先为所有参数分配虚拟寄存器
    scc_vec_foreach(func_meta->params, i) {
        scc_hir_value_ref_t param_ref = scc_vec_at(func_meta->params, i);
        get_vreg_for_value(ctx, param_ref);
    }

    scc_vec_foreach(ir_func->bblocks, i) {
        scc_hir_bblock_ref_t bb_ref = scc_vec_at(ir_func->bblocks, i);
        scc_hir_bblock_t *bb =
            scc_hir_module_get_bblock(ctx->hir_module, bb_ref);

        scc_vec_init(ctx->instrs);

        // 翻译指令
        scc_vec_foreach(bb->values, j) {
            scc_hir_value_ref_t val_ref =
                scc_vec_at(*SCC_HIR_BBLOCK_VALUES(bb), j);
            scc_hir_value_t *val =
                scc_hir_module_get_value(ctx->hir_module, val_ref);
            translate_hir_value(ctx, val, val_ref);
        }

        bb->values = *(scc_cfg_value_vec_t *)&ctx->instrs;
        // MOVE
        scc_vec_init(ctx->instrs);
    }

    // 清理本次函数翻译的临时映射
    scc_hashtable_drop(&ctx->value_to_vreg);
}

void scc_hir2lir(scc_lir_module_t *module, scc_hir_cprog_t *cprog) {
    LOG_INFO("HIR -> LIR lowering start (%zu funcs)",
             scc_vec_size(cprog->func_defs));
    Assert(module != nullptr && cprog != nullptr);

    // FIXME
    module->cfg_module = cprog->module.cfg_module;

    ir2lir_ctx_t ctx;
    ir2lir_ctx_init(&ctx, module, &cprog->module);

    // 1. 处理全局变量
    for (usize i = 0; i < scc_vec_size(cprog->global_vals); i++) {
        scc_hir_value_ref_t gv_ref = scc_vec_at(cprog->global_vals, i);
        scc_hir_value_t *galloc =
            scc_hir_module_get_value(&cprog->module, gv_ref);
        Assert(galloc != nullptr &&
               galloc->tag == SCC_HIR_VALUE_TAG_GLOBAL_ALLOC);
        scc_hir_value_t *val = scc_hir_module_get_value(
            &cprog->module, galloc->data.global_alloc.value);
        scc_lir_symbol_id_t id = SCC_CFG_ID_nullptr;

        scc_hir_type_t *gtype =
            scc_hir_module_get_type(&cprog->module, galloc->type);
        Assert(gtype->tag == SCC_HIR_TYPE_PTR);
        int size =
            scc_hir_module_type_size(&cprog->module, gtype->data.pointer.base);
        Assert(size > 0);
        if (val == nullptr) {
            // TODO char == 8 bit
            id = scc_lir_module_add_data(module, galloc->name,
                                         SCC_CFG_SYMBOL_KIND_DATA, nullptr,
                                         size / 8, 0);
        } else {
            scc_hir_buffer_t *data = &val->data.const_array.fields;
            Assert(scc_vec_size(*data) * 8 == size);
            // TODO char == 8 bit
            id = scc_lir_module_add_data(
                module, galloc->name, SCC_CFG_SYMBOL_KIND_DATA,
                scc_vec_unsafe_get_data(*data), size / 8, 0);
        }
        Assert(id != SCC_CFG_ID_nullptr);
    }

    // 2. 处理函数声明 (外部函数)
    for (usize i = 0; i < scc_vec_size(cprog->func_decls); i++) {
        scc_hir_func_ref_t func_ref = scc_vec_at(cprog->func_decls, i);
        scc_hir_func_t *func =
            scc_hir_module_get_func(&cprog->module, func_ref);
        if (!func)
            continue;
        scc_lir_symbol_id_t id = scc_lir_module_add_func_decl(
            module, func->name, SCC_HIR_FUNC_META(func)->defined);
        Assert(id != SCC_CFG_ID_nullptr);
        // 记录映射，供调用时使用
        scc_hashtable_set(&ctx.func_decl_map, (void *)(usize)func_ref,
                          (void *)func->name);
    }

    // 3. 处理函数定义
    for (usize i = 0; i < scc_vec_size(cprog->func_defs); i++) {
        scc_hir_func_ref_t func_ref = scc_vec_at(cprog->func_defs, i);
        scc_hir_func_t *func =
            scc_hir_module_get_func(&cprog->module, func_ref);
        if (!func)
            continue;

        translate_func(&ctx, func);
    }
    ir2lir_ctx_drop(&ctx);
}
