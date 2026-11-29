#!/usr/bin/env python3
"""
Inject Mansory mod into launcher.apk (Black Russia)
Run AFTER GitHub Actions build completes and artifacts are downloaded.

Usage:
1. Download build artifacts from GitHub Actions (libholisory.so + classes.dex)
2. Place them in /storage/emulated/0/Download/mansory_build/
3. Run: python3 inject_into_launcher.py
"""

import os
import sys
import subprocess
import shutil
import zipfile

LAUNCHER_APK = "/storage/emulated/0/Download/launcher.apk"
OUTPUT_APK = "/storage/emulated/0/Download/launcher_mansory.apk"
BUILD_DIR = "/storage/emulated/0/Download/mansory_build"
WORK_DIR = "/storage/emulated/0/Download/mansory_inject_work"

# Expected artifacts from GitHub Actions build
MANSORY_LIB = f"{BUILD_DIR}/libholisory.so"
MANSORY_DEX = f"{BUILD_DIR}/classes.dex"

def run_cmd(cmd, cwd=None):
    print(f"[+] {cmd}")
    result = subprocess.run(cmd, shell=True, cwd=cwd, capture_output=True, text=True)
    if result.returncode != 0:
        print(f"[-] Failed: {result.stderr}")
        return False
    if result.stdout:
        print(result.stdout[:500])
    return True

def check_prerequisites():
    if not os.path.exists(LAUNCHER_APK):
        print(f"[-] launcher.apk not found at {LAUNCHER_APK}")
        return False
    if not os.path.exists(MANSORY_LIB):
        print(f"[-] libholisory.so not found at {MANSORY_LIB}")
        print(f"    Download from GitHub Actions artifacts and place in {BUILD_DIR}/")
        return False
    if not os.path.exists(MANSORY_DEX):
        print(f"[-] classes.dex not found at {MANSORY_DEX}")
        print(f"    Download from GitHub Actions artifacts and place in {BUILD_DIR}/")
        return False
    return True

def main():
    if not check_prerequisites():
        return 1

    # Clean work dir
    if os.path.exists(WORK_DIR):
        shutil.rmtree(WORK_DIR)
    os.makedirs(WORK_DIR)

    print("[*] Decompiling launcher.apk...")
    if not run_cmd(f"apktool d -f -o {WORK_DIR}/launcher {LAUNCHER_APK}"):
        return 1

    # Copy libholisory.so to arm64-v8a
    lib_dir = f"{WORK_DIR}/launcher/lib/arm64-v8a"
    os.makedirs(lib_dir, exist_ok=True)
    shutil.copy2(MANSORY_LIB, f"{lib_dir}/libholisory.so")
    print(f"[+] Copied libholisory.so -> {lib_dir}/")

    # Copy classes.dex as classes7.dex
    shutil.copy2(MANSORY_DEX, f"{WORK_DIR}/launcher/classes7.dex")
    print(f"[+] Copied classes.dex -> classes7.dex")

    # Verify classes7.dex is valid
    if not run_cmd(f"unzip -l {WORK_DIR}/launcher/classes7.dex | head -5"):
        print("[-] classes7.dex verification failed")
        return 1

    # Rebuild APK
    print("[*] Rebuilding APK...")
    if not run_cmd(f"apktool b {WORK_DIR}/launcher -o {WORK_DIR}/unsigned.apk"):
        return 1

    # Sign APK (using debug keystore)
    print("[*] Signing APK...")
    keystore_paths = [
        "/data/data/com.termux/files/usr/etc/debug.keystore",
        os.path.expanduser("~/.android/debug.keystore"),
        "/storage/emulated/0/debug.keystore"
    ]
    keystore = None
    for k in keystore_paths:
        if os.path.exists(k):
            keystore = k
            break
    
    if keystore:
        if not run_cmd(f"apksigner sign --ks {keystore} --ks-pass pass:android --key-pass pass:android --out {OUTPUT_APK} {WORK_DIR}/unsigned.apk"):
            return 1
    else:
        print("[-] No debug keystore found. Generate one with:")
        print("    keytool -genkey -v -keystore debug.keystore -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 -storepass android -keypass android -dname \"CN=Android Debug,O=Android,C=US\"")
        return 1

    # Verify signature
    if not run_cmd(f"apksigner verify {OUTPUT_APK}"):
        return 1

    # Align
    print("[*] Zipalign...")
    run_cmd(f"zipalign -f -p 4 {OUTPUT_APK} {OUTPUT_APK}.aligned && mv {OUTPUT_APK}.aligned {OUTPUT_APK}")

    print(f"\n[+] SUCCESS! Modified APK: {OUTPUT_APK}")
    print("[*] Install on device: adb install -r launcher_mansory.apk")
    print("[*] In game, type '/mansory' in chat to toggle menu")
    return 0

if __name__ == "__main__":
    sys.exit(main())