/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibJS/Console.h>
#include <LibJS/Runtime/ConsoleObject.h>
#include <LibJS/Runtime/Realm.h>
#include <LibJS/Runtime/VM.h>
#include <LibWeb/Bindings/HostDefined.h>
#include <LibWeb/Bindings/IsolatedWorld.h>
#include <LibWeb/Bindings/MainThreadVM.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/Bindings/WrapperWorld.h>
#include <LibWeb/DOM/Document.h>
#include <LibWeb/HTML/Scripting/Environments.h>
#include <LibWeb/HTML/Window.h>

namespace Web::Bindings {

static bool s_isolated_worlds_exist = false;

bool isolated_worlds_exist()
{
    return s_isolated_worlds_exist;
}

void note_that_an_isolated_world_exists()
{
    s_isolated_worlds_exist = true;
}

GC::Ref<JS::Realm> create_isolated_world_realm(HTML::Window& window, String logical_id)
{
    VERIFY(!logical_id.is_empty());
    auto& principal_realm = window.principal_realm();
    auto& vm = main_thread_vm();

    // NB: The global this binding of the realm is the WindowProxy of the browsing context in the new world.
    auto wrapper_world = vm.heap().allocate<WrapperWorld>(WrapperWorld::Type::Extension, move(logical_id));
    auto execution_context = create_a_new_javascript_realm(HTML::principal_realm_settings_object(principal_realm).agent_cluster_cross_origin_isolation_mode(), window, window.browsing_context(), wrapper_world);

    auto& realm = *execution_context->realm();
    realm.set_host_defined(vm.heap().allocate<HostDefined>(*wrapper_world, principal_realm));
    cache_global_object_wrapper(realm);

    // The members of Window are defined on its wrapper once the realm has its intrinsics, as for the realm of the page.
    MUST(initialize_window_web_interfaces(window, realm));

    // What script in the world logs goes where the page's own logging goes.
    if (auto console_client = window.associated_document().console_client())
        realm.intrinsics().console_object()->console().set_client(*console_client);
    return realm;
}

}
