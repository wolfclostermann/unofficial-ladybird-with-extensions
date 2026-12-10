/*
 * Copyright (c) 2021, Luke Wilde <lukew@serenityos.org>
 * Copyright (c) 2022, Andreas Kling <andreas@ladybird.org>
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Cell.h>
#include <LibGC/CellAllocator.h>
#include <LibGC/Function.h>
#include <LibWeb/Export.h>
#include <LibWeb/Forward.h>

namespace Web::WebIDL {

enum class OperationReturnsPromise : u8 {
    Yes,
    No,
};

// https://webidl.spec.whatwg.org/#idl-callback-interface
class WEB_API CallbackType final : public GC::Cell {
    GC_CELL(CallbackType, GC::Cell);
    GC_DECLARE_ALLOCATOR(CallbackType);

public:
    // The realm that the callback's arguments are made in is the callback object's own.
    CallbackType(JS::Object& callback, HTML::EnvironmentSettingsObject& callback_context, OperationReturnsPromise = OperationReturnsPromise::No);
    CallbackType(JS::Object& callback, JS::Realm& callback_context, OperationReturnsPromise = OperationReturnsPromise::No);
    // For a callback that script passes in, see create_callback_from_script().
    CallbackType(JS::Object& callback, HTML::EnvironmentSettingsObject& callback_context, JS::Realm& callback_realm, OperationReturnsPromise = OperationReturnsPromise::No);

    JS::Realm& associated_realm() const;

    GC::NonnullMember<JS::Object> callback;

    // https://webidl.spec.whatwg.org/#dfn-callback-context
    GC::NonnullMember<HTML::EnvironmentSettingsObject> callback_context;

    // AD-HOC: The realm that the JS values made for the callback, such as its arguments and its this value, are made in.
    //         The callback context is a settings object, and an isolated world shares its settings object with the
    //         page, so its realm is the page's even for a content script's callback. Values made there would hand the
    //         content script the page's objects, and through them, the page the content script's functions. Blink makes
    //         them in the callback's own ScriptState instead.
    GC::NonnullMember<JS::Realm> callback_realm;

    // Non-standard property used to distinguish Promise-returning callbacks in callback-related AOs
    // NB: Kept in the embedder flags of the cell, so that the three members above fill the cell after its header.
    OperationReturnsPromise operation_returns_promise() const { return static_cast<OperationReturnsPromise>(embedder_flags()); }

private:
    virtual void visit_edges(Cell::Visitor&) override;
};

// The callback that script passes in as callback: the incumbent settings object is its callback context, and its callback
// realm is the callback object's own realm, or the current realm, the realm of the script that passed it, if the two
// are of different worlds.
WEB_API GC::Ref<CallbackType> create_callback_from_script(JS::VM&, JS::Object& callback, OperationReturnsPromise = OperationReturnsPromise::No);

// NB: A callback for the event listeners and the observers that LibWeb creates for itself, whose object is a built-in
//     function in the realm of the settings object, which is its callback context. The Rust bindings create it, see
//     Bindings/Rust/src/webidl/callback_type.rs. When called, the function runs the steps with the event that its first
//     argument is the wrapper of, or with null if it is not one.
using NativeCallbackSteps = GC::Function<void(DOM::Event*)>;
WEB_API GC::Ref<CallbackType> create_native_callback(HTML::EnvironmentSettingsObject&, GC::Ref<NativeCallbackSteps>);

}
