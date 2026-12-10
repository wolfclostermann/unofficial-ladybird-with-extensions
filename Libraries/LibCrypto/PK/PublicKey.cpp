/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/ScopeGuard.h>
#include <LibCrypto/OpenSSL.h>
#include <LibCrypto/PK/PublicKey.h>
#include <openssl/evp.h>
#include <openssl/x509.h>

namespace Crypto::PK {

ErrorOr<bool> verify_with_subject_public_key_info(ReadonlyBytes subject_public_key_info, Hash::HashKind hash_kind, ReadonlyBytes message, ReadonlyBytes signature)
{
    auto const* data = subject_public_key_info.data();
    auto* key = d2i_PUBKEY(nullptr, &data, static_cast<long>(subject_public_key_info.size()));
    if (!key)
        return false;
    ScopeGuard free_key = [&] { EVP_PKEY_free(key); };

    // Trailing bytes after the key are not part of it.
    if (data != subject_public_key_info.data() + subject_public_key_info.size())
        return false;

    auto* ctx = OPENSSL_TRY_PTR(EVP_MD_CTX_new());
    ScopeGuard free_ctx = [&] { EVP_MD_CTX_free(ctx); };
    OPENSSL_TRY(EVP_DigestVerifyInit_ex(ctx, nullptr, TRY(Hash::openssl_digest_name(hash_kind)), nullptr, nullptr, key, nullptr));
    // NB: Anything but 1 means the signature does not check out, including a malformed one.
    return EVP_DigestVerify(ctx, signature.data(), signature.size(), message.data(), message.size()) == 1;
}

}
