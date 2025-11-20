#include <lexer_stream.h>
#include <lexer_log.h>
#include <libcore.h>

// 内存流的具体实现结构

static usize read_buf(lexer_stream_t* _stream, char* buffer, usize count) {
    Assert(buffer != null && buffer != null);
    lexer_mem_stream_t* stream = (lexer_mem_stream_t*)_stream;

    usize remaining = stream->data_length - stream->curr_pos;
    usize to_read = (remaining < count) ? remaining : count;

    if (to_read > 0) {
        smcc_memcpy(buffer, stream->data + stream->curr_pos, to_read);
        stream->curr_pos += to_read;
    } else {
        LEX_WARN("Reading past end of stream [maybe count is too large or negative?]");
    }

    return to_read;
}

static int peek_char(lexer_stream_t* _stream) {
    Assert(_stream != null);
    lexer_mem_stream_t* stream = (lexer_mem_stream_t*)_stream;

    // 如果已经到达末尾，返回EOF
    if (stream->peek_pos >= stream->data_length) {
        return lexer_stream_eof; // EOF
    }

    return (int)(unsigned char)stream->data[stream->peek_pos++];
}

static int next_char(lexer_stream_t* _stream) {
    Assert(_stream != NULL);
    lexer_mem_stream_t* stream = (lexer_mem_stream_t*)_stream;

    // 如果已经到达末尾，返回EOF
    if (stream->curr_pos >= stream->data_length) {
        return lexer_stream_eof; // EOF
    }
    
    unsigned char ch = stream->data[stream->curr_pos++];
    if (stream->peek_pos < stream->curr_pos) {
        stream->peek_pos = stream->curr_pos;
    }
    return (int)ch;
}

static void reset_char(lexer_stream_t* _stream) {
    Assert(_stream != NULL);
    lexer_mem_stream_t* stream = (lexer_mem_stream_t*)_stream;

    stream->peek_pos = stream->curr_pos;
}

static void free_stream(lexer_stream_t* _stream) {
    Assert(_stream != null);
    lexer_mem_stream_t* stream = (lexer_mem_stream_t*)_stream;
    if (stream->owned) {
        smcc_free((void*)stream->data);
    }
}

lexer_stream_t* lexer_mem_stream_init(lexer_mem_stream_t* stream, const char* data, usize length, cbool need_copy) {
    if (stream == null || data == NULL || length == 0) {
        LEX_ERROR("param error");
        return null;
    }

    stream->owned = need_copy;
    if (need_copy) {
        char* buf = (char*)smcc_malloc(length);
        if (buf == null) {
            LEX_ERROR("malloc error");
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

    static const char name[] = "mem_stream";
    stream->stream.name = name;
    stream->stream.name_len = sizeof(name) - 1;
    
    stream->stream.read_buf = read_buf;
    stream->stream.peek_char = peek_char;
    stream->stream.next_char = next_char;
    stream->stream.reset_char = reset_char;
    stream->stream.free_stream = free_stream;

    return (void*)stream;
}
