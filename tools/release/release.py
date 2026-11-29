#!/usr/bin/env python3
"""Release tooling of the firmware. Needs Python 3.12+ and openssl, no packages.

package  turn the build directories of one version into release files and sign them
site     build the web flasher and the update manifests from downloaded releases
notes    changelog from the Conventional Commits since the previous release
"""

import argparse
import base64
import hashlib
import json
import pathlib
import re
import shutil
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
TAG_PREFIX = "firmware-v"
BOARDS = {
    "touchdown": {"chip": "ESP32", "name": "ESP32 TouchDown"},
    "tdeck": {"chip": "ESP32-S3", "name": "LilyGO T-Deck v1"},
}
VERSION = re.compile(r"(\d+)\.(\d+)\.(\d+)(?:-(alpha|beta|rc)(?:\.(\d+))?)?")
STAGES = {"alpha": 0, "beta": 1, "rc": 2, None: 3}
KEEP = 5  # releases that stay downloadable on the site


def version_key(version: str) -> tuple[int, ...]:
    """Same order as ota_version_compare() in the firmware, for tagged versions."""
    match = VERSION.fullmatch(version)
    if not match:
        raise ValueError(f"not a release version: {version!r}")
    major, minor, patch, stage, number = match.groups()
    return int(major), int(minor), int(patch), STAGES[stage], int(number or 0)


def channel_of(version: str) -> str:
    return "stable" if version_key(version)[3] == STAGES[None] else "beta"


def ota_message(board: str, version: str, min_version: str, size: int, sha256: str) -> bytes:
    """The signed text, byte for byte as ota_message() in the firmware builds it."""
    return f"oeradio-cockpit-ota-1\n{board}\n{version}\n{min_version}\n{size}\n{sha256}\n".encode()


def openssl(*arguments: str, data: bytes | None = None) -> bytes:
    return subprocess.run(["openssl", *arguments], input=data, capture_output=True, check=True).stdout


def sign(key: pathlib.Path, message: bytes) -> str:
    return base64.b64encode(openssl("dgst", "-sha256", "-sign", str(key), data=message)).decode()


def check_key_pair(key: pathlib.Path, public: pathlib.Path) -> None:
    """A release signed with another key would be refused by every device."""
    derived = openssl("pkey", "-in", str(key), "-pubout", "-outform", "DER")
    committed = openssl("pkey", "-pubin", "-in", str(public), "-outform", "DER")
    if derived != committed:
        sys.exit(f"the signing key does not belong to {public}")


def package(args: argparse.Namespace) -> None:
    version_key(args.version)
    check_key_pair(args.key, args.public_key)
    min_version = args.min_version_file.read_text().strip()
    version_key(min_version)
    args.out.mkdir(parents=True, exist_ok=True)
    release = {"version": args.version, "min_version": min_version, "boards": {}}
    sums = []

    def add(source: pathlib.Path, name: str) -> str:
        shutil.copyfile(source, args.out / name)
        sums.append(f"{hashlib.sha256(source.read_bytes()).hexdigest()}  {name}")
        return name

    for board, build in (entry.split("=", 1) for entry in args.build):
        if board not in BOARDS:
            sys.exit(f"unknown board {board!r}")
        build = pathlib.Path(build)
        flash = json.loads((build / "flasher_args.json").read_text())
        stem = f"oeradio-cockpit-{board}-v{args.version}"
        app = build / flash["app"]["file"]
        data = app.read_bytes()
        # esp_app_desc_t sits behind the image and segment headers; its version is at +16.
        built = data[48:80].split(b"\0")[0].decode()
        if built != args.version:
            sys.exit(f"{app} was built as version {built!r}, not {args.version!r}")
        digest = hashlib.sha256(data).hexdigest()
        parts = []
        for offset, file in sorted(flash["flash_files"].items(), key=lambda item: int(item[0], 16)):
            kind = "app" if file == flash["app"]["file"] else pathlib.Path(file).stem
            parts.append({"file": add(build / file, f"{stem}-{kind}.bin"), "offset": int(offset, 16)})
        release["boards"][board] = {
            "chip": BOARDS[board]["chip"],
            "app": {
                "file": f"{stem}-app.bin",
                "size": len(data),
                "sha256": digest,
                "sig": sign(args.key, ota_message(board, args.version, min_version, len(data), digest)),
            },
            "parts": parts,
            # One file for the first flash at offset 0, made with "esptool.py merge_bin".
            "merged": add(build / "merged.bin", f"{stem}.bin"),
        }
    (args.out / "release.json").write_text(json.dumps(release, indent=2) + "\n")
    (args.out / "SHA256SUMS").write_text("\n".join(sums) + "\n")
    print(f"packaged {args.version}: {', '.join(release['boards'])}")


def manifest_for_flasher(release: dict, base: str) -> dict:
    """The manifest format of ESP Web Tools. It picks the build by the chip it finds."""
    version = release["version"]
    return {
        "name": "oeradio-cockpit",
        "version": version,
        "new_install_prompt_erase": True,  # off by default, so settings survive
        "builds": [
            {
                "chipFamily": entry["chip"],
                "parts": [
                    {"path": f"{base}/{version}/{part['file']}", "offset": part["offset"]}
                    for part in entry["parts"]
                ],
            }
            for entry in release["boards"].values()
        ],
    }


def manifest_for_devices(release: dict, channel: str, url: str) -> dict:
    version = release["version"]
    return {
        "v": 1,
        "channel": channel,
        "boards": {
            board: {
                "version": version,
                "min_version": release["min_version"],
                "url": f"{url}/firmware/{version}/{entry['app']['file']}",
                "size": entry["app"]["size"],
                "sha256": entry["app"]["sha256"],
                "sig": entry["app"]["sig"],
            }
            for board, entry in release["boards"].items()
        },
    }


def write_json(path: pathlib.Path, value: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, separators=(",", ":")) + "\n")


def site(args: argparse.Namespace) -> None:
    releases = []
    for file in args.releases.glob("*/release.json"):
        release = json.loads(file.read_text())
        releases.append((version_key(release["version"]), release, file.parent))
    releases.sort(key=lambda item: item[0], reverse=True)

    latest = {}
    for _, release, _ in releases:
        latest.setdefault("beta", release)  # the beta channel also gets stable releases
        if channel_of(release["version"]) == "stable":
            latest.setdefault("stable", release)

    shutil.copytree(args.web / "static", args.out, dirs_exist_ok=True)
    logo = REPO / "assets/source/oeradio-logo.png"
    shutil.copyfile(logo, args.out / "logo.png")
    # The flashing code is served from here too, not from a CDN: "npm ci" in web/ provides it.
    tools = args.web / "node_modules/esp-web-tools/dist/web"
    if tools.is_dir():
        shutil.copytree(tools, args.out / "vendor/esp-web-tools", dirs_exist_ok=True)
    wanted = {release["version"] for _, release, _ in releases[:KEEP]}
    wanted |= {release["version"] for release in latest.values()}
    for _, release, folder in releases:
        if release["version"] not in wanted:
            continue
        target = args.out / "firmware" / release["version"]
        target.mkdir(parents=True, exist_ok=True)
        for entry in release["boards"].values():
            for name in [part["file"] for part in entry["parts"]]:
                shutil.copyfile(folder / name, target / name)
        write_json(args.out / f"manifest-{release['version']}.json",
                   manifest_for_flasher(release, "firmware"))
    for channel, release in latest.items():
        write_json(args.out / f"manifest-{channel}.json",
                   manifest_for_flasher(release, "firmware"))
        write_json(args.out / "ota" / f"{channel}.json",
                   manifest_for_devices(release, channel, args.url.rstrip("/")))
    write_json(args.out / "versions.json",
               {channel: release["version"] for channel, release in latest.items()})
    print(f"site: {', '.join(f'{c} {r['version']}' for c, r in latest.items()) or 'no releases'}")


SECTIONS = {"feat": "Neu", "fix": "Behoben", "perf": "Schneller und kleiner"}
COMMIT = re.compile(r"(\w+)(?:\([^)]*\))?(!)?: (.+)")


def changelog(subjects: list[str]) -> str:
    grouped: dict[str, list[str]] = {}
    for subject in subjects:
        match = COMMIT.fullmatch(subject)
        if not match:
            continue
        kind, breaking, text = match.groups()
        title = "Nicht abwärtskompatibel" if breaking else SECTIONS.get(kind, "Sonstiges")
        grouped.setdefault(title, []).append(f"- {text}")
    order = ["Nicht abwärtskompatibel", *SECTIONS.values(), "Sonstiges"]
    return "\n\n".join(f"## {t}\n" + "\n".join(grouped[t]) for t in order if t in grouped) + "\n"


def previous_tag(tags: list[str], version: str) -> str | None:
    """The newest earlier release; a stable release skips over its betas."""
    stable = channel_of(version) == "stable"
    earlier = []
    for tag in tags:
        other = tag.removeprefix(TAG_PREFIX)
        if VERSION.fullmatch(other) and version_key(other) < version_key(version):
            if not stable or channel_of(other) == "stable":
                earlier.append(other)
    return TAG_PREFIX + max(earlier, key=version_key) if earlier else None


def git(*arguments: str) -> list[str]:
    return subprocess.run(["git", *arguments], capture_output=True, text=True, check=True).stdout.split("\n")


def notes(args: argparse.Namespace) -> None:
    tag = TAG_PREFIX + args.version
    since = previous_tag([t for t in git("tag", "--list", TAG_PREFIX + "*") if t], args.version)
    span = f"{since}..{tag}" if since else tag
    subjects = [s for s in git("log", "--no-merges", "--format=%s", span) if s]
    tested = ("Auf echter Hardware getestet wird nur der ESP32 TouchDown, "
              "der Build für den T-Deck ist ungetestet.")
    print(f"{tested}\n\n{changelog(subjects)}", end="")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(required=True)
    path = pathlib.Path

    command = commands.add_parser("package")
    command.set_defaults(run=package)
    command.add_argument("--version", required=True)
    command.add_argument("--key", type=path, required=True, help="private signing key (PEM)")
    command.add_argument("--public-key", type=path, default=path("firmware/components/ota/ota_pubkey.pem"))
    command.add_argument("--min-version-file", type=path, default=path("tools/release/min_version"))
    command.add_argument("--build", action="append", required=True, metavar="BOARD=DIR")
    command.add_argument("--out", type=path, required=True)

    command = commands.add_parser("site")
    command.set_defaults(run=site)
    command.add_argument("--releases", type=path, required=True, help="one folder per release")
    command.add_argument("--web", type=path, default=path("web"))
    command.add_argument("--url", default="https://flash.oeradio.at")
    command.add_argument("--out", type=path, required=True)

    command = commands.add_parser("notes")
    command.set_defaults(run=notes)
    command.add_argument("--version", required=True)

    args = parser.parse_args()
    args.run(args)


if __name__ == "__main__":
    main()
