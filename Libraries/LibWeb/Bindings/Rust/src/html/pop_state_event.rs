/*
 * Copyright (c) 2024, Aliaksandr Kalenik <kalenik.aliaksandr@gmail.com>
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

//! PopStateEvent, https://html.spec.whatwg.org/multipage/nav-history-apis.html#popstateevent

use core::ffi::c_void;
use core::ptr::NonNull;

use ak::Utf16String;
use libjs_rust::api::{Trace, Value, Vm};

use crate::bindings::event_target::{CppEvent, current_high_resolution_time};
use crate::bindings::interface::{InterfaceCell, Ref, Wrappable, allocate};
use crate::bindings::lent_string::LentUtf16FlyString;
use crate::bindings::world_safe_value::WorldSafeValue;
use crate::bindings::{CallContext, WebIdlResult};
use crate::dom::event::EventInit;
use crate::html::history::history_state;

/// The dictionary PopStateEventInit of HTML/PopStateEvent.idl.
pub(crate) struct PopStateEventInit {
    pub(crate) parent: EventInit,
    pub(crate) state: Value,
    pub(crate) has_ua_visual_transition: bool,
}

// https://html.spec.whatwg.org/multipage/nav-history-apis.html#popstateevent
#[derive(Trace)]
pub(crate) struct PopStateEvent {
    event: CppEvent,
    // NB: Script of any world can read the state of an event it gets, so the state is kept per world.
    state: WorldSafeValue,
    has_ua_visual_transition: bool,
}

impl Wrappable for PopStateEvent {
    fn cpp_parent(&self) -> Option<NonNull<c_void>> {
        self.event.as_cpp_parent()
    }
}

impl PopStateEvent {
    pub(crate) fn create(
        vm: &Vm,
        time_stamp: f64,
        event_name: &Utf16String,
        event_init: PopStateEventInit,
    ) -> Ref<PopStateEvent> {
        let state = WorldSafeValue::new(vm, event_init.state);
        Self::create_with_state(
            vm,
            time_stamp,
            event_name,
            event_init.parent,
            state,
            event_init.has_ua_visual_transition,
        )
    }

    /// A new PopStateEvent whose state is kept as the script that stored it handed it over.
    fn create_with_state(
        vm: &Vm,
        time_stamp: f64,
        event_name: &Utf16String,
        event_init: EventInit,
        state: WorldSafeValue,
        has_ua_visual_transition: bool,
    ) -> Ref<PopStateEvent> {
        let event = CppEvent::create_for_owner_at(
            time_stamp,
            event_name,
            event_init.bubbles,
            event_init.cancelable,
            event_init.composed,
        );
        let object = allocate(vm, |_| PopStateEvent {
            event,
            state,
            has_ua_visual_transition,
        });
        object.event.set_owner(object);
        object
    }

    pub(crate) fn construct(
        cx: &mut CallContext,
        r#type: Utf16String,
        event_init_dict: PopStateEventInit,
    ) -> WebIdlResult<Ref<PopStateEvent>> {
        Ok(Self::create(
            cx.vm(),
            current_high_resolution_time(cx.realm()),
            &r#type,
            event_init_dict,
        ))
    }

    pub(crate) fn event(&self) -> &CppEvent {
        &self.event
    }

    // https://html.spec.whatwg.org/multipage/nav-history-apis.html#dom-popstateevent-state
    pub(crate) fn state(&self, cx: &mut CallContext) -> WebIdlResult<Value> {
        Ok(self.state.get(cx))
    }

    // https://html.spec.whatwg.org/multipage/nav-history-apis.html#dom-popstateevent-hasuavisualtransition
    pub(crate) fn has_ua_visual_transition(&self, _: &mut CallContext) -> WebIdlResult<bool> {
        Ok(self.has_ua_visual_transition)
    }
}

/// The Event of a new trusted PopStateEvent in the realm, with the state attribute initialized to the history object's
/// state, for the implementation to fire.
#[unsafe(no_mangle)]
pub extern "C" fn web_rust_pop_state_event_create(
    time_stamp: f64,
    r#type: LentUtf16FlyString<'_>,
    history: &InterfaceCell,
) -> *mut c_void {
    // NB: The event takes the history object's state over as it is kept, for script of each world to see as the history
    //     object hands it over.
    let state = history_state(history);
    let vm = Vm::of_this_thread();
    let event_init = EventInit {
        bubbles: false,
        cancelable: false,
        composed: false,
    };
    let r#type: Utf16String = r#type.to_utf16_fly_string().into();
    let event = PopStateEvent::create_with_state(vm, time_stamp, &r#type, event_init, state, false);
    event.event().as_ptr()
}
