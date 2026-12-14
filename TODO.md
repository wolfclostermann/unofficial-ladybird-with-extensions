# Extensions to-do

Work on the `web-extensions` branch, which lets Ladybird load unpacked Chrome extensions with
`--load-extension=<dir>`, starting with Vimium. Most useful items first.

## Bugs found in interactive testing

- [x] **Tab order:** report tab positions in the tab strip's order. `tab_views()` in
      `Libraries/LibWebView/ExtensionHost.cpp` walks an unordered `HashMap` of views, so `tab.index` is
      arbitrary and Vimium's `J`/`K` (previous/next tab) appear reversed.
- [x] **`F` (open link in new tab):** Vimium simulates a click with `metaKey` (macOS) or `ctrlKey` held.
      Make that synthetic click from the extension's isolated world open the link in a new tab.
- [x] **`b` (bookmarks):** not a bug. Vimium's bookmark completer lists nothing until you type a query (as in
      Chrome); typing matches bookmarks, including those in folders.
- [x] **`yy` (copy URL):** an extension's focused page may now write to the clipboard without a gesture, as in
      Chromium. The pages of loaded extensions may read the clipboard too, for Vimium's `p`/`P`.
- [x] **`/` (find):** the find box loses focus after each letter, probably when the page's selection
      changes to highlight a match.
- [x] **`o` (Vomnibar):** remove the blue outline drawn around the Vomnibar frame, which Chrome doesn't draw.
- [x] **Debugging:** `console.log` from content scripts doesn't reach the terminal; only thrown errors do.

- [x] **Strict CSP sites (ai.google):** `f` threw on Trusted Types and Vimium's styles were blocked. Content scripts
      are now exempt from the page's Trusted Types and inline-style rules, as in Chromium.

## Missing APIs Vimium uses

- [x] `tabs.move`, for `<<`/`>>`. Moves within a window only; `tabs.onMoved` isn't fired yet.
- [x] `sessions.restore`, for `X` (reopen a closed tab). Only the most recent; no session IDs or `getRecentlyClosed` yet.
- [x] `search.query`, for searching the web from `o`. Fails when no search engine is chosen (Ladybird's default).
- [x] The `chrome-extension://<id>/_favicon/` endpoint, for favicons in the Vomnibar. No default icon for pages without one.
- [x] `tabs.update({pinned})`, for Vimium's pin toggle. Fires `tabs.onUpdated` with `pinned`; `tabs.query({pinned})` works.
- [x] `tabs.onMoved`, also for moves the user makes (worked out from the tab strip order the UI reports).
- [ ] **Parked:** moving tabs between windows (`tabs.move` with `windowId`, `tabs.onAttached`/`onDetached`); there is one window, id 1.
      Needs real windows first, all checked in the Qt UI: the UI reports each window's tab order and focus (today
      `tab_order_changed` is one flat list), ExtensionHost keeps view -> window and gives `tab.windowId`/`index` per
      window, `windows.get/getAll/getCurrent/getLastFocused` list real windows, `currentWindow`/`lastFocusedWindow`
      queries and `tabs.onActivated` use them, `windows.onCreated/onRemoved/onFocusChanged` fire. Then `tabs.move` with
      `windowId` asks the UI to move the tab (Qt can already drag a tab to another window), and a tab whose window
      changed in a report fires `onDetached` then `onAttached`.
- [x] `sessions.getRecentlyClosed`, `sessions.restore` by session ID, `sessions.onChanged`. A closed window lists only
      the tab that was active in it, and `restore` resolves with the session as it was listed (no new tab IDs).
- [x] `history.onVisited` and `history.onVisitRemoved`. Vimium reads the history once and then follows these, so
      without them pages visited since it started never reached the Vomnibar (`o`) and removed ones stayed there.
- [x] `windows.create` (normal and popup windows), `get`, `getAll`, `getCurrent`, `getLastFocused`, `update` (focus) and
      `remove`, with `onCreated`, `onRemoved` and `onFocusChanged`; tabs know their window. Moving an existing tab into
      a new window (`tabId`, Vimium's `W`) is still missing.
- [x] `chrome.notifications` (`create`, `update`, `clear`, `getAll`, `getPermissionLevel`, `onClicked`, `onClosed`), which
      Vimium uses only to announce a major upgrade. Shown through the platform's notifications as the extension's; no
      icons, images or buttons (a list's items and a progress value are shown as text).

## Next phase: UI

- [x] An `about:extensions` page listing loaded extensions (and the ones that failed to load).
- [x] The toolbar button for extensions (`chrome.action`), with badges, per-tab state, `onClicked` and popups.
- [x] Enable, disable, reload and remove extensions from `about:extensions`.
- [x] Install an unpacked folder from the browser (Load Unpacked… on `about:extensions`).
- [x] Install packed `.crx` / `.zip` files from the browser (Install from File… on `about:extensions`). CRX3 only;
      signatures are checked.
- [x] Install from the Chrome Web Store by link or ID (Add from Web Store… on `about:extensions`), and keep `.crx`
      extensions with an `update_url` up to date: every 5 hours, Check for Updates, `runtime.requestUpdateCheck`,
      `runtime.onUpdateAvailable`; updates that ask for more permissions wait for Update and Allow.
- [x] A context menu on toolbar buttons: Options, Turn Off, Remove from Ladybird… (with a confirmation), Manage
      Extensions. Open about:extensions pages update when an extension changes elsewhere.
- [x] An extensions menu (puzzle-piece button) listing every extension with a toolbar button, with pinning, as in
      Chromium. Buttons are unpinned by default; pins and their order persist. `action.openPopup` and
      `action.getUserSettings().isOnToolbar` work. Pinned buttons can be dragged into another order.
- [x] An unpinned extension's button shows while its popup is open, and the popup hangs from it, as in Chromium.
- [x] Reach `about:extensions` without the puzzle-piece button: an Extensions item in the Ladybird and File menus, and
      an Extensions tab in `about:settings`, whose switch (on by default) keeps the button while no extensions load.
- [x] Keyboard commands: the manifest's `commands` and their suggested keys, `commands.onCommand` (granting `activeTab`),
      `_execute_action`/`_execute_browser_action` (a click on the toolbar button), `commands.getAll`, and a shortcuts view
      at `about:extensions#shortcuts` to change or remove them, kept in `extensions.json` (`"shortcuts"`). Ladybird's own
      reserved shortcuts stay fixed. Shortcuts only work while a tab's page has focus, not in the address bar or a popup.

## Other APIs

- [x] What Bitwarden's MV3 build needs: `importScripts()`, `i18n` with locales, `alarms`, `idle`, `contextMenus`,
      `offscreen`, `runtime.getContexts`, `management.getSelf`, registered and `MAIN`-world content scripts, and
      fetching from host permissions without CORS. It logs in to a local Vaultwarden and autofills (headless).
- [x] Try Bitwarden in the Qt UI with real input: popup, inline autofill menu, context menu items, ⌘⇧L. Done
      2026-11-30 and again in the manual checks of 2026-12-02.
- [x] Manifest V3 backgrounds (and MV2 event pages) stop after 30 s idle and start again for the events they listen
      for (`--extension-background-idle-timeout`). See `EXTENSIONS_STATUS.md`.
- [x] Timing tests for idle backgrounds in `test-webdriver-extensions.py`: the stop comes about 2 s after the last
      activity with a 2 s timeout (measured 2.01–2.06 s), events and API calls reset it, `runtime.onSuspend` is capped
      at 5 s (7.02–7.05 s), an event cancels a stop, MV2 persistent pages keep running, a timeout of 0 stops nothing.
- [x] Tried Bitwarden 2026.11 and Vimium 2.4.2 headless with idle backgrounds (2026-12-01, see `EXTENSIONS_STATUS.md`
      "Real extensions with idle backgrounds"). At the default 30 s, Bitwarden's background never goes idle (it calls
      `permissions.contains` every 10 s, as in Chrome) and everything works. Vimium works after every stop.
- [ ] WebSocket traffic keeping a background running (Chromium 116). Bitwarden doesn't need it, others might.
- [x] Bitwarden passkeys: it saves a passkey and signs in with it (headless, against a local Vaultwarden). LibWeb now
      has `PublicKeyCredential` and the `Authenticator*Response` interfaces, which Bitwarden's results are built on;
      Ladybird itself still has no authenticator, so they exist only while an extension is loaded (`[OnlyWithExtensions]`),
      and a browser without extensions shows pages the same interfaces as stock Ladybird.
- [x] A test hook, `internals.activateExtensionContextMenuItem()`, lists the extension items of the last context menu
      and chooses one, so WebDriver tests reach the whole path.
- [ ] `webRequest` events. Bitwarden reads sites' Permissions-Policy with `onHeadersReceived`, and does without it.
- [x] `tabs.query({active: true})` in headless mode: the tab WebDriver last switched to is the active one (before
      that, every visible tab counts).

- [x] `runtime.connect`, `tabs.connect` and ports.
- [x] `runtime.sendMessage` and `runtime.connect` reach every page of the extension (popup, pages in tabs, its frames
      in web pages), not only the background page. A port connects to every frame that takes it, as in Chromium.

## uBlock Origin

Start after merging upstream 2026.50.x (the fork is on 2026.48; the 2026.49.2 sync is in `ladybird-sync-49`). 2026.50
changes where the hooks go:

- The Hub now fetches every navigation, top-level and child frames, renderer- and browser-initiated, GET and POST
  (`8e1d5692eaa`, `b6c21a1d2fe`, `5489bdca28a`, `d3a27e1f7d3`; `Libraries/LibWebView/NavigationLoader.cpp`,
  `NavigationRequest.cpp`, `FetchController.cpp`), and checks navigation responses there (`2fa4eaeb070`). Rules and
  events for `main_frame` / `sub_frame` can run in the same process as `ExtensionHost`, with no new IPC.
- The built-in content blocker (adblock-rust) moved to `Libraries/LibFetch` (`be237df1bb8`), usable from processes
  without LibWeb. A request-rule engine belongs beside it. Subresources are still checked in the renderer
  (`ResourceLoader.cpp`, next to `ContentBlocker::the().is_filtered`).
- Much of Fetch now runs in Rust (`995811d6a1d`, `dc9a9e2e4a4`, `1318c583576`, `21cf1b4a40e`): expect conflicts with
  the fork's extension special cases in Fetch (host-permission CORS bypass, `chrome-extension:` loads).
- IndexedDB results now come back in the calling world (`63afdb7a8fc`, `f0d83458722`).

Target uBO Lite (Manifest V3, `declarativeNetRequest`) first: rules can be compiled and pushed to every process, as
the built-in blocker's are, so checks stay synchronous. Full uBO (Manifest V2, blocking `webRequest`) needs a round
trip to the background page for every request, and Chrome no longer supports Manifest V2.

- [ ] List every `chrome.*` call uBO Lite and full uBO (Chromium MV2 build) make, from their current sources, and
      check this list against it.
- [ ] Check that YouTube plays well in the merged build without extensions; it is the main test site and is heavy.

### uBO Lite: `declarativeNetRequest`

- [ ] Rule engine (C++ or Rust, in LibFetch): conditions `urlFilter` (its `||`, `|`, `^`, `*` syntax),
      `regexFilter` (RE2 syntax, `isUrlFilterCaseSensitive`), `requestDomains` / `excludedRequestDomains`,
      `initiatorDomains` / `excludedInitiatorDomains`, `resourceTypes` / `excludedResourceTypes`, `requestMethods`,
      `domainType`, `tabIds`; priorities and Chromium's action order (allow > allowAllRequests > block > upgradeScheme
      > redirect within a priority, and across extensions).
- [ ] Actions: `block`, `allow`, `allowAllRequests` (for a frame and everything in it), `upgradeScheme`, `redirect`
      (`extensionPath`, `url`, `transform` including `queryTransform` for `removeparam`, `regexSubstitution`) and
      `modifyHeaders` on request and response headers (uBO's `csp=` filters).
- [ ] Static rulesets from `declarative_net_request.rule_resources`; `updateEnabledRulesets`, `getEnabledRulesets`,
      `getAvailableStaticRuleCount`, `updateStaticRules` / `getDisabledRuleIds`.
- [ ] Dynamic rules (persisted with the extension's storage) and session rules: `updateDynamicRules`,
      `getDynamicRules`, `updateSessionRules`, `getSessionRules`; the `MAX_NUMBER_OF_*` and `GUARANTEED_*`
      constants; `isRegexSupported`.
- [ ] Push compiled rules to every WebContent (and the Hub for navigations), as the content blocker's rules are, and
      update them when an extension changes its rules, is turned off or removed.
- [ ] Check subresources in the renderer and navigations in the Hub; check every redirect hop again; WebSocket
      handshakes (`websocket` type) and worker requests too.
- [ ] Respect host permissions: `declarativeNetRequestWithHostAccess`, and redirects/header changes only on hosts the
      extension may access, as in Chromium.
- [ ] `setExtensionActionOptions({displayActionCountAsBadgeText})` and `getMatchedRules` / `onRuleMatchedDebug`
      (needs `declarativeNetRequestFeedback`); stubs are enough at first.
- [ ] Optimal / Complete modes: `scripting.registerContentScripts` with `world: 'MAIN'` at `document_start` must run
      before the page's first script (YouTube's scriptlets depend on it); `getRegisteredContentScripts`,
      `updateContentScripts`, `unregisterContentScripts`; procedural cosmetic filters' CSS from content scripts.
- [ ] `permissions.request` for `<all_urls>` from uBO Lite's settings page, and per-site host permissions.
- [ ] Test: install uBO Lite, try Basic / Optimal / Complete on a test page with known ads (add one to
      `Tests/LibWebView/Extensions/`), then YouTube (video ads, Shorts, ads fetched after playback starts).
- [ ] WebDriver test covering block, allow, redirect to an extension resource, `removeparam` and `modifyHeaders`.

### Full uBO (Manifest V2), later

- [ ] Blocking `webRequest`: `onBeforeRequest` (`cancel`, `redirectUrl`), `onBeforeSendHeaders`,
      `onHeadersReceived` (`responseHeaders`) with `["blocking"]`; details with `tabId`, `frameId`, `parentFrameId`,
      `type`, `initiator`, `requestId`, `method`. Subresource requests wait on the background page, so measure the
      cost. Also makes Bitwarden's `onHeadersReceived` fire (see above).
- [ ] Manifest V2 `tabs.executeScript` / `tabs.insertCSS` with `frameId`, `allFrames`, `runAt`, `matchAboutBlank`,
      `cssOrigin: 'user'` and `code`.
- [ ] Check `browserAction` icons (`imageData`), badge text and colours; `privacy.*` (no-op settings are enough);
      `storage.managed` returning `{}`; `unlimitedStorage`; `webNavigation.getAllFrames` / `getFrame` /
      `onCreatedNavigationTarget`.
- [ ] Test the dashboard, logger and element picker (module scripts in extension pages, an extension frame inside a
      web page).

## Housekeeping

- [x] Keep the test extensions and pages (a toy extension, a Vimium test page) in the repo or another permanent
      place. They are in `Tests/LibWebView/Extensions/` (see its README), with `tools/fetch-vimium.sh` for Vimium.
- [x] WebDriver's Navigate To opens an extension's own pages. `Tests/LibWebView/test-webdriver-extensions.py` checks
      content scripts, extension pages and messaging through WebDriver under CTest.
- [x] It also checks reload (and a failed one), remove, and that an extension turned off stays off after a restart.
- [x] Move the rest of the `tools/drive*.py` checks into it: Try Again, installed folders (and forgetting a missing
      one), turning an extension off closing its pages. Options, Load Unpacked… and Install from File… need a UI to open
      a tab or choose a file, so they stay manual checks.
- [x] Format the new code with clang-format (Xcode's 21 on the changed lines), prettier and ruff.
- [x] Close the security gaps before everyday use:
  - [x] an extension's frame could share a process with the web page around it;
  - [x] the browser process trusted a renderer's claim about which extension is calling an API;
  - [x] the `matches` of an extension's `web_accessible_resources` weren't checked;
  - [x] the page's CSP was bypassed for every `chrome-extension:` URL, not only web-accessible resources;
  - [x] permissions and host permissions weren't enforced;
  - [x] no tests showed that extension file paths can't leave the extension's directory (they found an escape from
        the web-accessible files, now fixed);
  - [x] `activeTab` (granted by clicking the toolbar button) and optional permissions (`permissions.request`, with a
        prompt) are supported. about:extensions lists granted optional permissions and can take them back.
- [x] Do an adversarial security review of all the extensions code added on this fork (IPC entry points, the
      `chrome-extension:` scheme, path handling, permission checks, process isolation, CRX parsing), looking for ways
      a web page or a malicious extension could get past the fixes above. Done on 2026-12-01; its findings are fixed
      or accepted, as listed in `EXTENSIONS_STATUS.md` section 4.2.
- [ ] Close the known gaps in `EXTENSIONS_STATUS.md` section 4.4:
  - [ ] keep tab IDs of private tabs out of what extensions that aren't allowed there can infer (separate ID spaces);
  - [ ] keep frame IDs per document in a table the UI process owns, rather than deriving them from document IDs;
  - [ ] deliver extension pages' Content-Security-Policy to workers once workers can load extension files;
  - [ ] find why Bitwarden's vault list is sometimes still loading after unlock in the `autofill-shortcut` gate
        (1 run in 8 to 1 in 4, with and without hiding `customElements` from isolated worlds);
  - [ ] route WebDriver's key actions through the UI process, as its mouse actions are, so that they count as the
        user's input for opening link tabs.
- [ ] Before the next release, close two gaps found in the 2026.50.1 sync:
  - [ ] **Restored sessions:** a session history entry restored from a UI snapshot (reopen closed tab, duplicate tab,
        restored windows, via `SessionHistory.cpp` `restore_from_ui_snapshot`) has no `extension_file_initiator`, so
        `CanonicalTraversable.cpp` falls back to `NavigationInitiator::Traversal {}` and `extension_file_requester_for`
        in `FetchController.cpp` treats it as `ExtensionPage`, giving back/forward full access to the extension's files.
        Save the initiator in the snapshot, or treat a missing one as a web page (web-accessible resources only).
  - [ ] **Clipboard permission:** the pages of loaded extensions read the whole clipboard without a prompt
        (`did_request_clipboard_entries` in `WebContentPage.cpp` checks only `is_origin_of_loaded_extension`). Require
        the `clipboardRead` permission in the manifest, as Chromium does, and fall back to the paste prompt otherwise.
- [x] Do the checks in `EXTENSIONS_STATUS.md` section 4.5 with a person at the Qt UI (install and permission prompts,
      toolbar button, ⌘⇧L, context menu, inline menu, how Qt draws isolated and informative text). Done 2026-12-02.
- [ ] Make the install prompt's Install button wait longer than 1 s (`install_button_delay_in_milliseconds` in
      `UI/Qt/Application.cpp`), as the tester asked; check that the permission-request and update prompts use the same
      delay.
- [ ] Installing the same `.zip` twice installs two copies, as each zip install gets a fresh ID (decision D15). Say in
      the install prompt when a zip extension of the same name is installed, and offer to replace it (its data is not
      kept) as well as to install another copy.
