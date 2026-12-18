### Compilation & package preparation

Hints related to command line compilation and package preparation
may be found in [shell script](../contrib/build_mingw@win.cmd) in project root.

#### Hints For Linux

Install the dependencies listed in [Software requirements](sw_requirements.md)
and build with CMake:

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build

If Qt is not found automatically, pass `-DQt6_DIR=/path/to/qt6/lib/cmake/Qt6`.
Use `-DENABLE_WEBVIEW=OFF` to build without the Qt WebEngine based embedded SSO
browser. See [GNU/Linux notes](linux.md) for details.

#### Hints For macOS

Install [Homebrew](https://docs.brew.sh/) system-wide:
```
/usr/bin/ruby -e "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/master/install)"
```
or locally:
```
mkdir homebrew && curl -L https://github.com/Homebrew/brew/tarball/master | tar xz --strip 1 -C homebrew
```
and continue:

```
# Install dependencies
brew install qt openconnect gnutls spdlog

cd openconnect-gui

# Build it
mkdir build-release
cd build-release
cmake -DCMAKE_BUILD_TYPE=Release -DQt6_DIR="$(brew --prefix qt)/lib/cmake/Qt6" ..
cmake --build . --parallel
```
