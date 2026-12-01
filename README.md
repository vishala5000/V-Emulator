# V Emulator - portable C++ Win32 app
**Everything is bundled. Nothing to install except your phone's USB driver.**
Zip contents: `Run.bat` (auto-picks 32/64-bit), `VEmulator.exe` (x64), `VEmulator-x86.exe` (x86),
`bin/` and `bin32/` each containing **full Android platform-tools** (`platform-tools/` + adb.exe),
**scrcpy** (modern) and **legacy/** (scrcpy 1.25 + adb for Windows 7/8).
Supported: Windows 7 SP1, 8, 8.1, 10, 11 (32-bit and 64-bit). Static CRT - no VCRedist needed.
The app auto-starts the bundled ADB server, auto-selects `bin`/`bin32`, and auto-falls back to the
legacy tools if the modern ones cannot run on your Windows.
## Use
1. Install your phone USB/ADB driver manually (sidebar **Drivers** opens Device Manager).
2. Enable Developer options -> USB debugging -> connect USB -> accept the RSA prompt.
3. **Install**: drag & drop .apk/.apks/.xapk -> auto `adb install` (queue + live log).
4. **Play**: phone screen mirrored inside the panel, full mouse/keyboard control.
   Right-click = Back, middle = Home, wheel = scroll, F11 = fullscreen, Esc = exit, F5 = refresh.
   **Fix ADB** restarts the bundled adb server if the phone is not detected.
