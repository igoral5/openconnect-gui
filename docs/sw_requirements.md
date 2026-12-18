### Software requirements
This chapter summarize actual development environment. Newer or older versions may work - feel free tweak main CMakeLists.txt and dependencies as you need.

#### Windows 10
This is target platform for the product.

- [Qt 6.2+ (incl. MinGW) & QtCreator](https://download.qt.io/official_releases/online_installers/) and choose:
    - Qt 6.2+/MinGW 64-bit
    - Tools/MinGW 64-bit
    - Tools/QtCreator component
    - Tools/QtCreator CDB Debugger support
- [NSIS 3.0+](https://sourceforge.net/projects/nsis)
- [CMake 3.12+](https://cmake.org/)
- [Git 2.7+](https://git-scm.com/)
- [spdlog](https://github.com/gabime/spdlog) (system packages, `find_package(spdlog CONFIG REQUIRED)`)

##### Externals

These projects will be downloaded automatically by CMake.

- [OpenConnect for MinGW32/MinGW64](https://github.com/horar/openconnect/releases)
- [TAP-windows](https://openvpn.net/index.php/open-source/downloads.html)
- [vpnc-scripts-win](https://gitlab.com/openconnect/vpnc-scripts)


#### GNU/Linux
See [GNU/Linux notes](linux.md) for package lists, build commands and
Linux-specific profile/SSO options.

##### Fedora 28
This is not main target platform, because openconnect is used by other projects integrated into desktop environments. On the other side - the minimum of required packages to build this GUI should be installed by following commands:

    sudo dnf install -y git gitflow
    sudo dnf install -y cmake gcc-c++
    sudo dnf install -y qt6-qtbase-devel qt6-qtwebengine-devel
    sudo dnf install -y gnutls-devel openconnect-devel spdlog-devel

Qt WebEngine (`qt6-qtwebengine-devel`) is required for the embedded SSO login
browser. Pass `-DENABLE_WEBVIEW=OFF` to CMake to build without it. The embedded
SSO flow requires libopenconnect >= 8.20 (API 5.7); opening the external browser
requires libopenconnect >= 9.00 (API 5.8).

#### MacOS
- MacOS 10.13+
- Xcode 10.0+ incl. command line tools
- [Qt online installer](https://download.qt.io/official_releases/online_installers/) and choose:
    - 6.2+ / "macOS" component
    - Tools/QtCreator component
- [Homebrew](https://brew.sh/) packages: `openconnect`, `gnutls`, `spdlog`
