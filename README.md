# V Emulator - ONE universal app
Final ZIP contains:
- **VEmulator-Setup.exe** - installer
- **VEmulator-Portable/VEmulator.exe** - the SAME single portable app

`VEmulator.exe` is one 32-bit executable that runs on **32-bit and 64-bit Windows 7 SP1 / 8 / 8.1 / 10 / 11**.
Everything is bundled in `bin/`: 32-bit adb + scrcpy (universal), scrcpy legacy for old Windows,
and the full Android platform-tools folder. No external downloads or runtime installs.
Only the phone USB driver is installed manually by the user.

Use: install phone driver -> enable USB debugging -> accept RSA prompt ->
**Install** (drag/drop APKs) or **Play** (mirror + full control).
