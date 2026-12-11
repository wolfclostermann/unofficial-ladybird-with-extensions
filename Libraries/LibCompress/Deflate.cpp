/*
 * Copyright (c) 2025, Altomani Gianluca <altomanigianluca@gmail.com>
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/MemoryStream.h>
#include <LibCompress/Deflate.h>

#include <zlib.h>

namespace Compress {

static Error handle_zlib_error(int ret)
{
    switch (ret) {
    case Z_ERRNO:
        return Error::from_errno(errno);
    case Z_NEED_DICT:
        return Error::from_string_literal("zlib data needs dictionary");
    case Z_DATA_ERROR:
        return Error::from_string_literal("zlib data error");
    case Z_STREAM_ERROR:
        return Error::from_string_literal("zlib stream error");
    case Z_VERSION_ERROR:
        return Error::from_string_literal("zlib version mismatch");
    case Z_MEM_ERROR:
        return Error::from_errno(ENOMEM);
    default:
        return Error::from_string_literal("zlib error");
    }
}

ErrorOr<NonnullOwnPtr<DeflateDecompressor>> DeflateDecompressor::create(MaybeOwned<Stream> stream)
{
    auto buffer = TRY(AK::FixedArray<u8>::create(16 * 1024));

    auto* zstream = new (nothrow) z_stream {};
    if (!zstream)
        return Error::from_errno(ENOMEM);
    // Negative window bits mean raw deflate data.
    if (auto ret = inflateInit2(zstream, -MAX_WBITS); ret != Z_OK) {
        delete zstream;
        return handle_zlib_error(ret);
    }

    auto* decompressor = new (nothrow) DeflateDecompressor(move(buffer), move(stream), zstream);
    if (!decompressor) {
        inflateEnd(zstream);
        delete zstream;
        return Error::from_errno(ENOMEM);
    }
    return adopt_own(*decompressor);
}

ErrorOr<ByteBuffer> DeflateDecompressor::decompress_all(ReadonlyBytes bytes)
{
    auto decompressor = TRY(create(make<FixedMemoryStream>(bytes)));
    return TRY(decompressor->read_until_eof(4096));
}

DeflateDecompressor::DeflateDecompressor(AK::FixedArray<u8> buffer, MaybeOwned<Stream> stream, z_stream* zstream)
    : m_stream(move(stream))
    , m_zstream(zstream)
    , m_buffer(move(buffer))
{
}

DeflateDecompressor::~DeflateDecompressor()
{
    inflateEnd(m_zstream);
    delete m_zstream;
}

ErrorOr<Bytes> DeflateDecompressor::read_some(Bytes bytes)
{
    m_zstream->avail_out = bytes.size();
    m_zstream->next_out = bytes.data();

    if (m_zstream->avail_in == 0) {
        auto in = TRY(m_stream->read_some(m_buffer.span()));
        m_zstream->avail_in = in.size();
        m_zstream->next_in = m_buffer.data();
    }

    auto ret = inflate(m_zstream, Z_NO_FLUSH);

    if (ret != Z_OK && ret != Z_STREAM_END && ret != Z_BUF_ERROR)
        return handle_zlib_error(ret);

    // No progress was possible, with no more input, at the end of the stream, and no output: Nothing can change that.
    if (ret == Z_BUF_ERROR && m_zstream->avail_in == 0 && m_stream->is_eof() && bytes.size() == m_zstream->avail_out)
        return Error::from_string_literal("No decompression progress on EOF stream");

    if (ret == Z_STREAM_END) {
        inflateReset(m_zstream);
        if (m_zstream->avail_in == 0)
            m_eof = true;
    }

    return bytes.slice(0, bytes.size() - m_zstream->avail_out);
}

ErrorOr<size_t> DeflateDecompressor::write_some(ReadonlyBytes)
{
    return Error::from_errno(EBADF);
}

bool DeflateDecompressor::is_eof() const
{
    return m_eof;
}

bool DeflateDecompressor::is_open() const
{
    return m_stream->is_open();
}

void DeflateDecompressor::close()
{
}

u32 crc32(ReadonlyBytes bytes)
{
    uLong crc = ::crc32(0L, Z_NULL, 0);
    // NB: zlib takes at most a uInt at a time.
    while (!bytes.is_empty()) {
        auto chunk = bytes.slice(0, min(bytes.size(), static_cast<size_t>(1u << 30)));
        crc = ::crc32(crc, chunk.data(), static_cast<uInt>(chunk.size()));
        bytes = bytes.slice(chunk.size());
    }
    return static_cast<u32>(crc);
}

}
