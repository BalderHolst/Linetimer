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
parser.add_argument("--serial", type=str, help="Specify the serial port to open after flashing")
parser.add_argument("--baud", type=int, default=115200, help="Baud rate for serial communication (default: 115200)")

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
run("cmake -DPICO_BOARD=pico ..", cwd=BUILD_DIR)
run("make", cwd=BUILD_DIR)

if args.flash:
    info("Flashing firmware...")
    run(f"sudo picotool load -v -x {BUILD_DIR}/main.uf2 -f")

    if args.serial:

        while os.path.exists(args.serial) is False:
            info(f"Waiting for serial port {args.serial} to appear...")
            time.sleep(0.1)

        info(f"Opening serial port {args.serial}...")
        subprocess.run(["minicom", "-b", str(args.baud), "-o", "-D", args.serial])
