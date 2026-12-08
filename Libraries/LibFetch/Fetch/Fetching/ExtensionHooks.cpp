/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibFetch/Fetch/Fetching/ExtensionHooks.h>

namespace Web::Fetch::Fetching {

static ExtensionHooks s_extension_hooks;

void set_extension_hooks(ExtensionHooks hooks)
{
    s_extension_hooks = hooks;
}

bool extension_lets_request_bypass_content_security_policy(Infrastructure::Request const& request)
{
    return s_extension_hooks.request_bypasses_content_security_policy && s_extension_hooks.request_bypasses_content_security_policy(request);
}

bool extension_lets_request_bypass_cors(Infrastructure::Request const& request)
{
    return s_extension_hooks.request_bypasses_cors && s_extension_hooks.request_bypasses_cors(request);
}

}
