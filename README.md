# Architecture — SDL3 / Xmake

A lightweight C++ application starter based on [TheCherno/Architecture](https://github.com/TheCherno/Architecture). It retains the Core/App layout and layer-driven application loop, using SDL3 for windowing, input and accelerated 2D rendering.

## Requirements

- Xmake 3.1.3 or newer, and the xclang addon.
- xclang on PATH (the SDK's actual `bin` directory, not a package-manager shim).
- On Windows, Ninja on PATH for SDL's upstream dependency build.

The project uses C++26 mode. SDL3 is its only application library. Xmake resolves and builds the pinned SDL3 3.4.20 package; that upstream recipe uses CMake internally. The project itself has no CMake configuration. No MSYS2, separate GLFW, GLAD, GLM or image library is needed.

### One-time Windows setup

Use your existing managed toolchain, or install the tools with WinGet and Pixi:

```powershell
winget install --id Xmake-io.Xmake --exact --installer-type portable
winget install --id prefix-dev.pixi --exact
pixi global install --channel https://conda.clice.io --channel conda-forge --environment cpp --with xclang clice
pixi global install --channel conda-forge ninja
```

Add the Pixi global binaries directory and the SDK's `envs/cpp/opt/xclang/bin` directory to PATH. If you use a custom PIXI_HOME, both paths are relative to that directory. Restart your terminal and editor after changing PATH.

On Xmake 3.1.3, repository-based addon installation may incorrectly try MSVC before xclang is configured. Install the official addon locally once instead (skip if already installed):

```powershell
git clone --branch v1.0.2 --depth 1 https://github.com/xmake-addons/xclang.git xclang-addon
xmake addon --install ./xclang-addon
```

Run that from a tools directory, outside this project. The local addon is intentionally declared without a semantic version in xmake.lua because Xmake registers local addons as "latest". The source checkout is pinned to v1.0.2. See the [official addon instructions](https://github.com/xmake-addons/xclang). For other platforms install the corresponding native xclang SDK and addon; the Windows default target is MinGW-w64, not an MSYS2 installation.

## Build, run and test

From the repository root:

```sh
xmake -y
xmake run App
xmake test
```

If xclang is not discoverable on PATH, configure once with its SDK directory:

```powershell
xmake f -c -p mingw -a x86_64 --sdk="$env:PIXI_HOME/envs/cpp/opt/xclang" -m debug -y
xmake -y
```

Use `xmake f -m release` or `xmake f -m releasedbg` to switch modes. The latter keeps debug symbols. Commit the generated `xmake-requires.lock` after a successful dependency resolution; do not commit the generated compilation database or build output.

The demo uses a moving rectangle, a clickable overlay and an alternate layer. Click anywhere outside the overlay to move the rectangle; press 1 / 2 or click Switch layer to change the base layer. Escape quits. The debug text is intentionally just SDL's built-in debugging font, not a production text renderer.

## Editors

Install [Clice](https://docs.clice.io/clice/) and the official [Xmake extension for Zed](https://github.com/xmake-io/xmake-zed). The automatic compilation database rule writes `build/compile_commands.json` after a build; Clice discovers it without a separate .clangd file. To refresh it explicitly, use `xmake project -k compile_commands --lsp=clangd build`. The export format is Clice's documented Xmake format, not a clangd dependency.

The project includes Zed's C/C++ language-server selection. To automatically install the two extensions, merge into **user** Zed settings:

```json
{
  "auto_install_extensions": {
    "xmake": true,
    "clice": true
  }
}
```

The Xmake extension provides native build, run and debug tasks when xmake.lua is active. For debugging, grant the extension's documented xmake process execution capability in your user settings (on Windows use xmake.exe), then restart Zed. Choose xmake: debug or xmake: run from the debugger. To access the tasks from other files, follow the extension's instructions for copying tasks into your user tasks file. No custom build or debugger wrapper is required.

Neovim can use its existing Clice/CodeLLDB configuration with the same build database. Use Xmake from the terminal or the editor's native tasks. The project doesn't require editor-specific absolute paths.

## Structure

- `Core/Source/Core/Application.*` owns SDL, the window, renderer and layer stack.
- `Core/Source/Core/Layer.h` provides event, update and render callbacks.
- `App/Source/` contains the example layers and entry point.
- `Tests/Source/` tests the real SDL dummy video/software renderer, reverse event propagation, deferred layer replacement and stopping the application.

SDL events and renderer handles are used directly. Layers borrow the application and renderer; ownership stays with Application. The application is single-window and runs on the main thread. Configure it before Run; transitions requested during callbacks are applied after the callback phase. Layers are destroyed before SDL rendering resources. No singleton, custom input event hierarchy or rendering API abstraction is necessary.

The default renderer is deliberately 2D. Projects needing 3D or custom shaders can choose SDL_GPU, OpenGL, Vulkan or another backend without requiring the starter to maintain them all. C++ named modules and import std are not required by the starter.

## License

The original [TheCherno/Architecture](https://github.com/TheCherno/Architecture) uses [The Unlicense](https://unlicense.org/). The license is retained in this fork. SDL3 has its own zlib license.
