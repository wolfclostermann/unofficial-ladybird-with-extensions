/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibFetch/Export.h>

namespace Web::Fetch::Infrastructure {

class Request;

}

// The WebExtensions support of this process is in LibWeb, which LibFetch does not link. LibWeb installs these hooks
// when the UI process gives this process its extensions; without them, Fetch treats no request specially.
namespace Web::Fetch::Fetching {

struct ExtensionHooks {
    // Whether a page's Content Security Policy leaves a request for a web accessible resource of an extension alone.
    bool (*request_bypasses_content_security_policy)(Infrastructure::Request const&) { nullptr };

    // Whether a request of an extension's own page to a host its host permissions cover is exempt from CORS.
    bool (*request_bypasses_cors)(Infrastructure::Request const&) { nullptr };
};

FETCH_API void set_extension_hooks(ExtensionHooks);

[[nodiscard]] FETCH_API bool extension_lets_request_bypass_content_security_policy(Infrastructure::Request const&);
[[nodiscard]] FETCH_API bool extension_lets_request_bypass_cors(Infrastructure::Request const&);

}
