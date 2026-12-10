/*
 * Copyright (c) 2022, David Tuin <davidot@serenityos.org>
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Types.h>
#include <LibJS/HostObjectABI.h>
#include <LibJS/Runtime/Value.h>
#include <LibWeb/Forward.h>

// Reporting exceptions, which runs in Rust (Libraries/LibWeb/Bindings/Rust/src/html/exception_reporting.rs).
extern "C" {

// Steps 2 and 3 of the task that report an exception queues for a dedicated worker's global object: fires an error
// event at the Worker object, and reports the exception for its relevant global object if that is not handled. Lends
// the strings for the call.
void web_html_fire_worker_error_event(Web::HTML::EnvironmentSettingsObject* outside_settings, Web::DOM::EventTarget* worker, FlatPtr message, FlatPtr filename, u32 lineno, u32 colno);

// Reports the exception for the global object, which fires an error event at it: the steps of report an exception
// with omitError false and no script.
void web_html_report_an_exception(JS::Object* global, JSValue exception);
}

namespace Web::HTML {

// https://html.spec.whatwg.org/multipage/webappapis.html#report-an-exception
// NB: For the fork's C++ that runs script itself, as content scripts and the isolated worlds of Internals do.
inline void report_an_exception(JS::Object& global, JS::Value exception)
{
    web_html_report_an_exception(&global, exception.encoded());
}

}
