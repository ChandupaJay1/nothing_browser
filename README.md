# Noting Browser

A lightweight, low-memory tabbed web browser written in **C++20** using **WebKitGTK 6.0** and **GTK 4**.

## Memory-Saving Design

- **Strict WebKit Memory Pressure Limits**: Configures `WebKitMemoryPressureSettings` (default `256 MB` cap per process, conservative/strict/kill thresholds) on both `WebKitWebContext` and `WebKitNetworkSession`.
- **Minimal Cache Model**: Uses `WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER` and disables `enable-page-cache`, `enable-dns-prefetching`, `enable-webgl`, `enable-media-stream`, and `enable-smooth-scrolling` by default.
- **True Background Tab Unloading**: Inactive tabs exceeding `--idle-seconds` (default `120s`)—or manually suspended via **Sleep BG**—call `webkit_web_view_terminate_web_process()` and destroy their `WebKitWebView`, reclaiming renderer memory until clicked again.
- **Per-Tab JavaScript Toggle**: Flip `JS: ON / OFF` per tab (or start globally without JS via `--no-js`).
- **Ephemeral Mode**: `--ephemeral` disables disk cache and persistent cookies.

## Building on Windows (via WSL2 / WSLg) or Linux

WebKitGTK 6.0 requires Linux (or **WSL2 with WSLg** on Windows 11/10).

### 1. Install WSL2 (from Windows PowerShell, if not installed)

```powershell
wsl --install -d Ubuntu
```

Restart if prompted, then open Ubuntu and install the build dependencies:

```bash
sudo apt update
sudo apt install -y g++ cmake ninja-build pkg-config libgtk-4-dev libwebkitgtk-6.0-dev
```

### 2. Configure, Build, and Test

Inside Ubuntu / WSL2 (from this project folder, `/mnt/c/Users/Chandupa/Documents/XAMPP/htdocs/noting_browser`):

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

### 3. Run

```bash
./build/noting_browser
```

Useful low-memory flags:

```bash
# Ultra-low-memory mode: 160 MB cap, 45s idle suspension, JS off by default, ephemeral session
./build/noting_browser --mem-limit-mb 160 --idle-seconds 45 --no-js --ephemeral
```

Run `./build/noting_browser --help` for all options.

## Testing Online via GitHub

### GitHub Codespaces (Live GUI in Browser)

1. Open the repository on GitHub and click **Code → Codespaces → Create codespace on main**.
2. Wait for the setup to finish (it installs `libgtk-4-dev` + `libwebkitgtk-6.0-dev` and builds `./build/noting_browser`).
3. Open the **Ports** tab, open port **6080** (`Desktop (noVNC)`) in your browser, and connect (default password: `vscode`).
4. Run the browser from the Codespace terminal:

```bash
DISPLAY=:1 ./build/noting_browser
```

### GitHub Actions (Automated Build & Tests)

Every push to `main` triggers [`.github/workflows/ci.yml`](.github/workflows/ci.yml) on `ubuntu-24.04` to compile `noting_browser` and run `ctest`.

