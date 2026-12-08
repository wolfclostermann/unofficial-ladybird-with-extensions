/*
 * Copyright (c) 2025, Luke Wilde <luke@ladybird.org>
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/String.h>
#include <LibTextCodec/Decoder.h>
#include <LibWebCommon/ContentSecurityPolicy/Directives/SerializedDirective.h>
#include <LibWebCommon/ContentSecurityPolicy/Policy.h>
#include <LibWebCommon/ContentSecurityPolicy/SerializedPolicy.h>
#include <LibWebCommon/ContentSecurityPolicy/SerializedPolicyDirectives.h>

namespace Web::ContentSecurityPolicy {

// https://w3c.github.io/webappsec-csp/#abstract-opdef-parse-a-serialized-csp
NonnullRefPtr<Policy> Policy::parse_a_serialized_csp(Variant<ByteString, String> serialized, Source source, Disposition disposition)
{
    // To parse a serialized CSP, given a byte sequence or string serialized, a source source, and a disposition disposition,
    // execute the following steps.
    // This algorithm returns a Content Security Policy object. If serialized could not be parsed, the object’s directive
    // set will be empty.

    // 1. If serialized is a byte sequence, then set serialized to be the result of isomorphic decoding serialized.
    auto serialized_string = serialized.has<String>()
        ? serialized.get<String>()
        : TextCodec::isomorphic_decode(serialized.get<ByteString>());

    // 2. Let policy be a new policy with an empty directive set, a source of source, and a disposition of disposition.
    auto policy = adopt_ref(*new Policy);
    policy->m_pre_parsed_policy_string = serialized_string;
    policy->m_source = source;
    policy->m_disposition = disposition;

    // 3. For each token returned by strictly splitting serialized on the U+003B SEMICOLON character (;):
    //    ...
    // NB: The steps that split serialized into directives are shared with the browser, which reads policies too.
    for (auto& directive : parse_the_directives_of_a_serialized_csp(serialized_string))
        policy->m_directives.append(Directives::Directive::create(move(directive.name), move(directive.value)));

    // 4. Return policy.
    return policy;
}

NonnullRefPtr<Policy> Policy::parse_a_serialized_csp(Utf16View serialized, Source source, Disposition disposition)
{
    auto serialized_utf8 = MUST(serialized.to_utf8());
    return parse_a_serialized_csp(serialized_utf8, source, disposition);
}

NonnullRefPtr<Policy> Policy::create_from_serialized_policy(SerializedPolicy const& serialized_policy)
{
    auto policy = adopt_ref(*new Policy);

    for (auto const& serialized_directive : serialized_policy.directives)
        policy->m_directives.append(Directives::Directive::create(serialized_directive.name, serialized_directive.value));

    policy->m_disposition = serialized_policy.disposition;
    policy->m_source = serialized_policy.source;
    policy->m_self_origin = serialized_policy.self_origin;
    policy->m_pre_parsed_policy_string = serialized_policy.pre_parsed_policy_string;
    return policy;
}

bool Policy::contains_directive_with_name(Utf16View name) const
{
    auto maybe_directive = m_directives.find_if([name](auto const& directive) {
        return directive.name() == name;
    });
    return !maybe_directive.is_end();
}

Directives::Directive const* Policy::get_directive_by_name(Utf16View name) const
{
    auto maybe_directive = m_directives.find_if([name](auto const& directive) {
        return directive.name() == name;
    });

    if (!maybe_directive.is_end())
        return &*maybe_directive;

    return nullptr;
}

SerializedPolicy Policy::serialize() const
{
    Vector<Directives::SerializedDirective> serialized_directives;

    for (auto const& directive : m_directives)
        serialized_directives.append(directive.serialize());

    return SerializedPolicy {
        .directives = move(serialized_directives),
        .disposition = m_disposition,
        .source = m_source,
        .self_origin = m_self_origin.value(),
        .pre_parsed_policy_string = m_pre_parsed_policy_string,
    };
}

void Policy::remove_directive(Utf16FlyString const& name)
{
    m_directives.remove_all_matching([&name](auto const& directive) {
        return directive.name() == name;
    });
}

void Policy::set_self_origin(URL::Origin const& origin)
{
    m_self_origin = origin;
}

}
