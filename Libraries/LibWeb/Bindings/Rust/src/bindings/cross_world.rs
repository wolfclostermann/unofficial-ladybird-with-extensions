/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

//! JS values that cross between wrapper worlds. The gate is LibWeb's C++ Bindings::value_for_world()
//! (Libraries/LibWeb/Bindings/CrossWorld.h), so that there is one.

use core::ffi::c_void;
use core::ptr::NonNull;

use libjs_rust::api::{Gc, Promise, PromiseState, Value, Vm};

use crate::bindings::CallContext;
use crate::bindings::services::web_bindings_value_for_world;

/// The value as script of the realm of the call context may see it: the value itself if it is a primitive or belongs
/// to the realm, and otherwise what Bindings::value_for_world() gives for a value of another wrapper world.
pub(crate) fn value_for_world(cx: &CallContext, value: Value) -> Value {
    if !value.is_object() {
        return value;
    }
    let realm = cx.realm();
    if value.as_object().shape().realm() == realm {
        return value;
    }
    // SAFETY: The realm and the value are live, and LibWeb returns a live value.
    unsafe { Value::from_raw(web_bindings_value_for_world(realm.as_ptr().cast(), value.to_raw())) }
}

/// Adds the reactions to the pending promise as PerformPromiseThen does, but leaves the promise unhandled if it was, for
/// Bindings::value_for_world()'s promise of another world that follows it: reading the promise in another world must
/// not change what script of its own world observes, which still gets its unhandled rejection reported.
///
/// # Safety
///
/// The promise must be a live, pending Promise, and the reactions live functions or undefined.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn web_bindings_react_to_pending_promise_without_handling(
    promise: *mut c_void,
    on_fulfilled: u64,
    on_rejected: u64,
) {
    // SAFETY: Guaranteed by the caller.
    let promise = unsafe { Gc::<Promise>::from_non_null(NonNull::new_unchecked(promise.cast())) };
    assert!(promise.state() == PromiseState::Pending);
    let vm = Vm::of_this_thread();
    // SAFETY: Guaranteed by the caller.
    let (on_fulfilled, on_rejected) = unsafe { (Value::from_raw(on_fulfilled), Value::from_raw(on_rejected)) };
    promise.perform_then_on_pending_without_handling(vm, on_fulfilled, on_rejected);
}
