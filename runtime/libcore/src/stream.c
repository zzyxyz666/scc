#include <core_log.h>
#include <core_stream.h>

// 内存流的具体实现结构
static usize read_buf(core_stream_t *_stream, char *buffer, usize count) {
    Assert(buffer != null && buffer != null);
    core_mem_stream_t *stream = (core_mem_stream_t *)_stream;

    usize remaining = stream->data_length - stream->curr_pos;
    usize to_read = (remaining < count) ? remaining : count;

    if (to_read > 0) {
        smcc_memcpy(buffer, stream->data + stream->curr_pos, to_read);
        stream->curr_pos += to_read;
    } else {
        LOG_WARN("Reading past end of stream "
                 "[maybe count is too large or negative?]");
    }

    return to_read;
}

static int peek_char(core_stream_t *_stream) {
    Assert(_stream != null);
    core_mem_stream_t *stream = (core_mem_stream_t *)_stream;

    // 如果已经到达末尾，返回EOF
    if (stream->peek_pos >= stream->data_length) {
        return core_stream_eof; // EOF
    }

    return (int)(unsigned char)stream->data[stream->peek_pos++];
}

static int next_char(core_stream_t *_stream) {
    Assert(_stream != NULL);
    core_mem_stream_t *stream = (core_mem_stream_t *)_stream;

    // 如果已经到达末尾，返回EOF
    if (stream->curr_pos >= stream->data_length) {
        return core_stream_eof; // EOF
    }

    unsigned char ch = stream->data[stream->curr_pos++];
    if (stream->peek_pos < stream->curr_pos) {
        stream->peek_pos = stream->curr_pos;
    }
    return (int)ch;
}

static void reset_char(core_stream_t *_stream) {
    Assert(_stream != NULL);
    core_mem_stream_t *stream = (core_mem_stream_t *)_stream;

    stream->peek_pos = stream->curr_pos;
}

static void free_stream(core_stream_t *_stream) {
    Assert(_stream != null);
    core_mem_stream_t *stream = (core_mem_stream_t *)_stream;

    // FIXME maybe double free?
    cstring_free(&stream->stream.name);

    if (stream->owned) {
        smcc_free((void *)stream->data);
    }
}

core_stream_t *core_mem_stream_init(core_mem_stream_t *stream, const char *data,
                                    usize length, cbool need_copy) {
    if (stream == null || data == null) {
        LOG_ERROR("param error");
        return null;
    }

    if (length == 0) {
        LOG_WARN("input memory is empty");
        need_copy = false;
    }

    stream->owned = need_copy;
    if (need_copy) {
        char *buf = (char *)smcc_malloc(length);
        if (buf == null) {
            LOG_ERROR("malloc error");
            return null;
        }

        smcc_memcpy(buf, data, length);
        stream->data = buf;
    } else {
        stream->data = data;
    }
    stream->data_length = length;
    stream->curr_pos = 0;
    stream->peek_pos = 0;

    stream->stream.name = cstring_from_cstr("mem_stream");

    stream->stream.read_buf = read_buf;
    stream->stream.peek_char = peek_char;
    stream->stream.next_char = next_char;
    stream->stream.reset_char = reset_char;
    stream->stream.free_stream = free_stream;

    return (void *)stream;
}
