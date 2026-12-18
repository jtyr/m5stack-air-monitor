"""Prints the firmware version as a build flag (git describe, or a dev marker)."""

import subprocess

try:
    version = subprocess.check_output(
        ["git", "describe", "--tags", "--always", "--dirty"],
        stderr=subprocess.DEVNULL,
        text=True,
    ).strip()
    version = version.removeprefix("v")
except (OSError, subprocess.CalledProcessError):
    version = "0.1.0-dev"

print(f'-DFW_VERSION=\\"{version}\\"')
