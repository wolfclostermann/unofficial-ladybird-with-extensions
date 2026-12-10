/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibGC/WeakInlines.h>
#include <LibWeb/Bindings/HostDefined.h>
#include <LibWeb/Bindings/IsolatedWorld.h>
#include <LibWeb/Bindings/PlatformObject.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/Bindings/WrapperWorld.h>

namespace Web::Bindings {

GC_DEFINE_ALLOCATOR(WrapperWorld);

WrapperWorld::WrapperWorld(Type type, String logical_id)
    : m_type(type)
    , m_logical_id(move(logical_id))
{
    VERIFY(m_type == Type::Extension || m_logical_id.is_empty());
    if (m_type == Type::Extension)
        note_that_an_isolated_world_exists();
}

WrapperWorld::~WrapperWorld() = default;

void WrapperWorld::detach()
{
    VERIFY(!is_main_world());
    if (m_detached)
        return;
    m_detached = true;
    m_derived_promises.clear();
}

GC::Ptr<JS::Object> WrapperWorld::derived_promise_for(JS::Object const& source_promise, JS::Realm const& realm) const
{
    auto const* derived_promise = m_derived_promises.get(source_promise);
    // NB: The main world spans the realms of its agent, and each has promises of its own.
    if (!derived_promise || &derived_promise->shape().realm() != &realm)
        return nullptr;
    return const_cast<JS::Object*>(derived_promise);
}

void WrapperWorld::set_derived_promise(JS::Object& source_promise, JS::Object& derived_promise)
{
    m_derived_promises.set(source_promise, derived_promise);
}

WrapperWorld& host_defined_wrapper_world(JS::Realm& realm)
{
    return *host_defined_of(realm).wrapper_world;
}

WrapperWorld const& host_defined_wrapper_world(JS::Realm const& realm)
{
    return *host_defined_of(realm).wrapper_world;
}

}
