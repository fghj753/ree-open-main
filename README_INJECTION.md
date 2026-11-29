# Mansory Mod Injection into launcher.apk

## Prerequisites
- Termux with: `apktool`, `apksigner`, `zipalign`, `openjdk-17`
- Original `launcher.apk` (Black Russia) at `/storage/emulated/0/Download/launcher.apk`

## Build & Inject Process

### 1. Build the mod (GitHub Actions)
Push to GitHub → Actions → "Create Android APK" → wait for completion → download artifacts:
- `libholisory.so` (from `app/build/intermediates/cxx/Debug/.../arm64-v8a/`)
- `classes.dex` (from `app/build/intermediates/dex/debug/`)

### 2. Prepare build artifacts
```bash
mkdir -p /storage/emulated/0/Download/mansory_build
# Copy downloaded artifacts to:
# /storage/emulated/0/Download/mansory_build/libholisory.so
# /storage/emulated/0/Download/mansory_build/classes.dex
```

### 3. Run injection script
```bash
cd /storage/emulated/0/Download
python3 inject_into_launcher.py
```

### 4. Install modified APK
```bash
adb install -r /storage/emulated/0/Download/launcher_mansory.apk
```

## Usage in Game
1. Launch Black Russia (modified launcher_mansory.apk)
2. Enter game
3. Open chat
4. Type `/mansory` and send
5. Menu toggles open/close

## How It Works
- Mod is injected as **donor** into the game APK
- `libholisory.so` added to `lib/arm64-v8a/`
- Java classes added as `classes7.dex`
- `SendChatMessage` hooked natively to detect `/mansory` command
- Menu renders via ImGui in game's render loop

## Troubleshooting
- **"classes7.dex not found"**: Ensure multidex is enabled in game (it is - has classes6.dex)
- **"libholisory.so not loaded"**: Check logcat for `MansoryCheat` tag
- **Menu doesn't open**: Verify hook offset `0x01745F64` matches current game version
- **Crash on launch**: Check `logcat -s MansoryCheat` for errors

## Updating Offsets
Offsets in `hook_game_functions()` (main.cpp:2189-2193):
```cpp
uintptr_t findplayerped = libaddr + 0x00B85690;
uintptr_t sendmessage = libaddr + 0x01745F64;  // SendChatMessage - CRITICAL for /mansory
uintptr_t addchatmessage = libaddr + 0x00BE4FFC;
uintptr_t findgroundz = libaddr + 0x005B1338;
uintptr_t global_playerpool = libaddr + 0x021C5030;
```
Update from `/storage/emulated/0/Download/Telegram/Offsets.h` when game updates.