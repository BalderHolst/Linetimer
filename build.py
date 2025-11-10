#!/usr/bin/env python3

# """
# Script for building and flashing firmware for the PICO
# """

import os
import sys
import subprocess
import argparse
import time

parser = argparse.ArgumentParser(description="Build and optionally flash firmware for the PICO.")
parser.add_argument("--flash", action="store_true", help="Flash the firmware after building")
parser.add_argument("--connect", action="store_true", help="Connect to external wifi")


args = parser.parse_args()

BUILD_DIR = "build"

def info(msg: str) -> None:
    print(f"[INFO] {msg}")

def run(cmd: str, **kwargs):
    info(f"RUNNINT: {cmd}")
    result = subprocess.run(cmd, shell=True, **kwargs)
    if result.returncode != 0:
        sys.exit(result.returncode)

# Check is submodules are initialized
if not os.path.isdir("./external/pico-sdk/lib"):
    info("Submodules not initialized. Initializing...")
    run("git submodule update --init --recursive")

info("Building project...")
os.makedirs(BUILD_DIR, exist_ok=True)

if args.connect:
    run("EXTERNAL_AP=1 cmake -DPICO_BOARD=pico ..", cwd=BUILD_DIR)
else:
    run("cmake -DPICO_BOARD=pico ..", cwd=BUILD_DIR)

run("make -j8", cwd=BUILD_DIR)

if args.flash:
    info("Flashing firmware...")
    run(f"sudo picotool load -v -x {BUILD_DIR}/main.uf2 -f")
