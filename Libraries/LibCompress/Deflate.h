/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/ByteBuffer.h>
#include <AK/FixedArray.h>
#include <AK/MaybeOwned.h>
#include <AK/Stream.h>

extern "C" {
typedef struct z_stream_s z_stream;
}

namespace Compress {

// Raw deflate data (RFC 1951), without the zlib or gzip wrapping, as in zip archives.
class DeflateDecompressor final : public Stream {
    AK_MAKE_NONCOPYABLE(DeflateDecompressor);

public:
    static ErrorOr<NonnullOwnPtr<DeflateDecompressor>> create(MaybeOwned<Stream>);
    static ErrorOr<ByteBuffer> decompress_all(ReadonlyBytes);

    virtual ~DeflateDecompressor() override;

    virtual ErrorOr<Bytes> read_some(Bytes) override;
    virtual ErrorOr<size_t> write_some(ReadonlyBytes) override;
    virtual bool is_eof() const override;
    virtual bool is_open() const override;
    virtual void close() override;

private:
    DeflateDecompressor(AK::FixedArray<u8>, MaybeOwned<Stream>, z_stream*);

    MaybeOwned<Stream> m_stream;
    z_stream* m_zstream { nullptr };
    bool m_eof { false };
    AK::FixedArray<u8> m_buffer;
};

// The CRC-32 of zip archives and gzip data (ISO 3309).
u32 crc32(ReadonlyBytes);

}
