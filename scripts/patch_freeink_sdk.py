"""
PlatformIO pre: script: apply the custom patches in scripts/freeink_sdk_patches/ to the freeink-sdk
submodule via `git apply`, so the fork does not need a second fork of the SDK. A patch that neither
applies nor is applied already fails the build: re-review it after an SDK update.
"""

from pathlib import Path
import subprocess


def apply_patches(project_dir):
    sdk = Path(project_dir) / "freeink-sdk"
    for patch in sorted((Path(project_dir) / "scripts" / "freeink_sdk_patches").glob("*.patch")):

        def git_apply(*options):
            command = ["git", "apply", "--ignore-whitespace", *options, str(patch.resolve())]
            return subprocess.run(command, cwd=sdk, capture_output=True, text=True)

        if git_apply("--reverse", "--check").returncode == 0:
            continue
        result = git_apply()
        if result.returncode != 0:
            raise RuntimeError(f"{patch.name} does not fit this freeink-sdk version:\n{result.stderr}")
        print(f"freeink-sdk: applied {patch.name}")


if "Import" in globals():
    Import("env")  # noqa: F821
    apply_patches(env.subst("$PROJECT_DIR"))  # noqa: F821
