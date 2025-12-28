/**
 * @file pprocessor.c
 * @brief C语言预处理器实现
 */

#include <lex_parser.h>
#include <pp_macro.h>
#include <pp_parse.h>
#include <pp_token.h>
#include <pprocessor.h>

#ifdef TEST_MODE
#define MAX_MACRO_EXPANSION_DEPTH 16
#else
#define MAX_MACRO_EXPANSION_DEPTH 64 // 防止无限递归的最大展开深度
#endif

static int pp_stream_read_char(scc_probe_stream_t *_stream) {
    scc_pp_stream_t *stream = (scc_pp_stream_t *)_stream;
    Assert(stream != null);
    int ch;

READ_BUF:
    if (stream->tmp_stream != null &&
        (ch = scc_probe_stream_consume(stream->tmp_stream)) != scc_stream_eof) {
        return ch;
    }
RETRY:
    scc_probe_stream_reset(stream->input);
    ch = scc_probe_stream_peek(stream->input);

    if (ch == '#') {
        scc_pp_parse_directive(stream->input, &stream->pos,
                               &stream->self->macro_table);
        scc_probe_stream_sync(stream->input);
        goto RETRY;
    } else if (scc_lex_parse_is_identifier_prefix(ch)) {
        cbool ret =
            scc_pp_expand_macro(stream->input, &stream->self->macro_table,
                                &stream->tmp_stream, MAX_MACRO_EXPANSION_DEPTH);
        if (ret == false) {
            LOG_ERROR("macro_expand_error");
        }
        goto READ_BUF;
    } else if (scc_probe_stream_next(stream->input) == '/') {
        ch = scc_probe_stream_peek(stream->input);
        if (ch == '/') {
            scc_probe_stream_reset(stream->input);
            scc_lex_parse_skip_line(stream->input, &stream->pos);
            scc_probe_stream_sync(stream->input);
        } else if (ch == '*') {
            scc_probe_stream_reset(stream->input);
            scc_lex_parse_skip_block_comment(stream->input, &stream->pos);
            scc_probe_stream_sync(stream->input);
        }
    }

    // 非标识符字符，直接消费并返回
    return scc_probe_stream_consume(stream->input);
}

static void pp_stream_drop(scc_probe_stream_t *_stream) {
    scc_pp_stream_t *stream = (scc_pp_stream_t *)_stream;
    Assert(stream != null);
    scc_cstring_free(&stream->stream.name);
    if (stream->tmp_stream) {
        scc_probe_stream_drop(stream->tmp_stream);
    }
    scc_free(_stream);
}

static scc_probe_stream_t *pp_stream_init(scc_pproc_t *self,
                                          scc_probe_stream_t *input) {
    scc_pp_stream_t *stream = scc_malloc(sizeof(scc_pp_stream_t));
    if (stream == null) {
        LOG_FATAL("Failed to allocate memory for output stream");
        return null;
    }

    if (self == null) {
        scc_free(stream);
        return null;
    }

    stream->self = self;
    stream->input = input;

    stream->tmp_stream = null;
    stream->pos = scc_pos_create();

    stream->stream.name = scc_cstring_from_cstr("pp_stream");
    stream->stream.consume = pp_stream_read_char;
    stream->stream.peek = null;
    stream->stream.next = null;
    stream->stream.sync = null;
    stream->stream.reset = null;
    stream->stream.back = null;
    stream->stream.read_buf = null;
    stream->stream.is_at_end = null;
    stream->stream.drop = pp_stream_drop;

    return (scc_probe_stream_t *)stream;
}

scc_probe_stream_t *scc_pproc_init(scc_pproc_t *pp, scc_probe_stream_t *input) {
    if (pp == null || input == null) {
        return null;
    }

    pp->stream = pp_stream_init(pp, input);
    if (pp->stream == null) {
        return null;
    }

    scc_pp_marco_table_init(&pp->macro_table);

    return pp->stream;
}

// 销毁预处理器
void scc_pproc_drop(scc_pproc_t *pp) {
    if (pp == null)
        return;

    scc_pp_macro_table_drop(&pp->macro_table);

    // 清理流
    if (pp->stream) {
        scc_probe_stream_drop(pp->stream);
        pp->stream = null;
    }
}
