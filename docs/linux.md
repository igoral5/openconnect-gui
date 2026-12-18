### GNU/Linux notes

This page describes Linux-specific build, runtime and profile features added
along with the Qt 6 port.

#### Build requirements

- Qt 6.2 or newer with `Core`, `Gui`, `Widgets`, `Network`, `Concurrent`,
  `StateMachine` and (unless disabled) `WebEngineWidgets` components
- CMake 3.12+ and a C++17 compiler
- GnuTLS development files
- libopenconnect development files (9.x recommended; see SSO below)
- spdlog development files (system package, `find_package(spdlog CONFIG REQUIRED)`)

Example on Gentoo:

    sudo emerge dev-qt/qtbase dev-qt/qtwebengine dev-libs/spdlog \
        net-libs/gnutls net-vpn/openconnect
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DQt6_DIR=/usr/lib64/cmake/Qt6
    cmake --build build
    ./build/bin/openconnect-gui

On Fedora:

    sudo dnf install -y cmake gcc-c++ gnutls-devel openconnect-devel \
        spdlog-devel qt6-qtbase-devel qt6-qtwebengine-devel
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build

The embedded SSO browser depends on Qt WebEngine Widgets. If it is not needed
or not available, configure with `-DENABLE_WEBVIEW=OFF`; the Qt WebEngine
dependency and the embedded browser dialog are then omitted.

#### Running as root

On Linux the GUI normally runs as root because it creates the TUN device and
executes `vpnc-script`. When started with effective UID 0, the application sets
`QTWEBENGINE_DISABLE_SANDBOX=1` before creating the Qt application object,
otherwise Chromium/QtWebEngine refuses to start.

On KDE Wayland sessions an XCB platform plugin may be required:

    sudo QT_QPA_PLATFORM=xcb ./build/bin/openconnect-gui

Profiles and logs are stored in the root user's configuration directories
(`/root/.config/OpenConnect-GUI Team/` and
`/root/.local/share/OpenConnect-GUI Team/`).

#### Profile options

- **Authentication group from URL.** The group name is taken from the gateway
  URL path, e.g. `https://vpn.example.com/group`. The group field in the profile
  dialogs is read-only and updated while typing the gateway. If the server
  offers an authgroup selection form, the group derived from the URL is used to
  preselect the matching entry (by option name or label).
- **VPNC script.** Each profile can specify its own `vpnc-script` path
  (default: the path configured at build time, usually
  `/etc/vpnc/vpnc-script`). Resolution order is:
  1. `OPENCONNECT_GUI_VPNC_SCRIPT` environment variable,
  2. profile setting,
  3. build-time default.

  Relative paths are resolved against the application directory. Note that the
  legacy `VPNC_SCRIPT` environment variable is intentionally not used: wrapper
  scripts may read it as the path to the underlying script, which would cause
  infinite recursion when the wrapper itself is passed in that variable.
- **CSD wrapper / CSD user.** For Cisco hostscan (CSD) the profile can specify
  a wrapper script (e.g. `/usr/libexec/openconnect/csd-post.sh`) and the user
  that runs it (default `nobody`). When the wrapper field is empty, CSD setup
  is skipped. If hostscan is requested without a wrapper, openconnect reports
  an error asking for `--csd-wrapper`.

#### Single sign-on (SSO)

- **Embedded browser** (libopenconnect >= 8.20, API 5.7). When the server
  requests an SSO login, the GUI opens a modal dialog with a `QWebEngineView`
  using an off-the-record profile. The current URI and cookies are passed back
  to libopenconnect via `openconnect_webview_load_changed()` until the login
  flow completes. Build with `-DENABLE_WEBVIEW=OFF` to omit this feature.
- **External browser** (libopenconnect >= 9.00, API 5.8). The GUI registers
  `openconnect_set_external_browser_callback()` as well; the server selects the
  browser mode (`sso-v2-browser-mode`). When running as root, the browser is
  launched as the desktop session user (detected via `SUDO_UID`/`SUDO_USER`,
  the X11 display socket owner, or `/run/user/*`) with the session environment,
  using `runuser` and `gio open` (falling back to `xdg-open`).

#### Single instance

A second launch of the GUI (same UID) connects to the running instance over a
local socket named `openconnect-gui-<uid>` (`QLocalServer::UserAccessOption`)
and restores the main window from the tray. This behavior is controlled by the
`Settings/singleInstanceMode` setting (enabled by default).

#### Troubleshooting

- If the process is killed with `SIGKILL` (or `SIGTERM` in some setups), the
  `vpnc-script` disconnect hook does not run and the VPN DNS/routing entries may
  remain. Clean them up with the script or resolver tool used on the system
  (for openresolv: `resolvconf -d <interface>`).
- The GUI does not install firewall rules; routing is fully delegated to
  `vpnc-script`. If VPN routes overlap local container subnets, use a custom
  `vpnc-script` or route-aware wrapper in the profile.
