#!/usr/bin/env python3
#
# Copyright (c) 2026-present, the Ladybird developers.
#
# SPDX-License-Identifier: BSD-2-Clause

import argparse
import json
import runpy
import subprocess
import tempfile
import time

from pathlib import Path

helpers = runpy.run_path(str(Path(__file__).with_name("test-webdriver-delete-session.py")))


def run_test(webdriver_binary):
    with tempfile.TemporaryDirectory() as directory:
        config = Path(directory) / "config"
        config.mkdir()
        # Settings.json can't be written while a directory has its name.
        settings_path = config / "Settings.json"
        settings_path.mkdir()

        process, port = helpers["launch_webdriver"](webdriver_binary, "--headless", "--profile-path", directory)
        session = None
        try:
            session = helpers["create_session"](port)

            def command(path, body):
                status, payload, raw = helpers["request"](port, "POST", f"/session/{session}/{path}", body)
                assert status == 200, raw
                return payload["value"]

            def script(source):
                return command("execute/sync", {"script": source, "args": []})

            def open_settings():
                command("url", {"url": "about:blank"})
                command("url", {"url": "about:settings#privacy"})
                command(
                    "execute/async",
                    {
                        "script": """
                        const done = arguments[0];
                        function loaded() { return document.querySelector('#config-list input'); }
                        if (loaded()) return done();
                        const observer = new MutationObserver(() => {
                            if (!loaded()) return;
                            observer.disconnect();
                            done();
                        });
                        observer.observe(document.documentElement, {childList: true, subtree: true});
                    """,
                        "args": [],
                    },
                )

            # NB: This fork takes a setting from the settings page only with the user's input, so a click sends it.
            def change(name, data):
                return helpers["send_web_ui_messages_with_click"](port, session, [[name, data]], "loadSettings")

            def note_shown():
                return script(
                    "const note = document.querySelector('#save-failed-note'); return !!note && !note.hidden;"
                )

            open_settings()
            assert not note_shown(), "The page warned of a failed save before any save"

            assert script("window.scrollTo(0, document.documentElement.scrollHeight); return window.scrollY > 0;")
            changes = change("setGlobalPrivacyControl", True)
            assert changes == {"globalPrivacyControl": True, "saveFailed": True}, changes
            assert note_shown(), "The page didn't warn that the change wasn't saved"
            assert script("""
                const rect = document.querySelector('#save-failed-note').getBoundingClientRect();
                return rect.top >= 0 && rect.bottom <= window.innerHeight;
            """), "The warning was out of view on a scrolled page"

            open_settings()
            assert note_shown(), "A page opened after the failed save didn't warn of it"

            settings_path.rmdir()
            changes = change("setGlobalPrivacyControl", False)
            assert changes == {"globalPrivacyControl": False, "saveFailed": False}, changes
            assert not note_shown(), "The warning stayed after the settings were saved"
            assert json.loads(settings_path.read_text())["globalPrivacyControl"] is False

            settings_path.unlink()
            settings_path.mkdir()
            changes = change("setGlobalPrivacyControl", True)
            assert changes == {"globalPrivacyControl": True, "saveFailed": True}, changes

            settings_path.rmdir()
            command("url", {"url": "about:welcome"})
            command(
                "execute/async",
                {
                    "script": """
                    const done = arguments[0];
                    const options = document.querySelector('#setup-options');
                    if (!options.disabled) return done();
                    const observer = new MutationObserver(() => {
                        if (options.disabled) return;
                        observer.disconnect();
                        done();
                    });
                    observer.observe(options, {attributes: true, attributeFilter: ['disabled']});
                """,
                    "args": [],
                },
            )
            # NB: As above, the first-run setup is completed with a click. The page then leaves for the new tab page, or
            #     stays to show the error.
            helpers["click_to_run"](port, session, "ladybird.sendMessage('completeFirstRun');")
            result = None
            deadline = time.monotonic() + 10
            while result is None and time.monotonic() < deadline:
                status, payload, raw = helpers["request"](port, "GET", f"/session/{session}/url")
                assert status == 200, raw
                if not payload["value"].startswith("about:welcome"):
                    result = "firstRunCompleted"
                elif script("return document.querySelector('#save-status')?.textContent ?? '';"):
                    result = "firstRunError"
                else:
                    time.sleep(0.05)
            assert result == "firstRunCompleted", result
            open_settings()
            assert not note_shown(), "The warning stayed after the first-run setup saved the settings"

            print("PASS: the settings page warns while settings can't be saved")
        finally:
            try:
                if session is not None:
                    helpers["request"](port, "DELETE", f"/session/{session}")
            finally:
                process.terminate()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("webdriver_binary")
    run_test(parser.parse_args().webdriver_binary)
