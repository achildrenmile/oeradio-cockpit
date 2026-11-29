"""Run with: python3 -m unittest discover -s tools/release"""

import argparse
import base64
import contextlib
import io
import json
import pathlib
import subprocess
import tempfile
import unittest

import release

REPO = pathlib.Path(__file__).resolve().parents[2]
SHA = "0123456789abcdef" * 4


def make_key(folder: pathlib.Path, name: str = "key") -> tuple[pathlib.Path, pathlib.Path]:
    key, public = folder / f"{name}.pem", folder / f"{name}.pub.pem"
    release.openssl("ecparam", "-name", "prime256v1", "-genkey", "-noout", "-out", str(key))
    release.openssl("pkey", "-in", str(key), "-pubout", "-out", str(public))
    return key, public


def make_build(folder: pathlib.Path, version: str) -> pathlib.Path:
    build = folder / f"build-{version}"
    build.mkdir()
    app = bytearray(b"\xe9" + bytes(299))
    app[48 : 48 + len(version)] = version.encode()
    files = {"0x1000": "bootloader.bin", "0x8000": "partition-table.bin", "0x20000": "app.bin"}
    for name in files.values():
        (build / name).write_bytes(bytes(app) if name == "app.bin" else name.encode())
    (build / "merged.bin").write_bytes(b"merged")
    (build / "flasher_args.json").write_text(
        json.dumps({"flash_files": files, "app": {"file": "app.bin"}})
    )
    return build


class Versions(unittest.TestCase):
    def test_order_matches_the_firmware(self):
        ordered = ["0.1.0", "0.2.0-alpha", "0.2.0-beta.1", "0.2.0-beta.2", "0.2.0-rc.1",
                   "0.2.0", "0.10.0"]
        self.assertEqual(sorted(reversed(ordered), key=release.version_key), ordered)

    def test_channels(self):
        self.assertEqual(release.channel_of("1.0.0"), "stable")
        self.assertEqual(release.channel_of("1.0.0-rc.1"), "beta")
        with self.assertRaises(ValueError):
            release.channel_of("1.0")

    def test_min_version_lets_the_first_beta_update(self):
        # A pre-release sorts before its release, so "0.1.0" would send 0.1.0 betas to USB.
        minimum = (REPO / "tools/release/min_version").read_text().strip()
        self.assertLessEqual(release.version_key(minimum), release.version_key("0.1.0-beta.1"))

    def test_previous_tag(self):
        tags = [f"firmware-v{v}" for v in ("0.1.0", "0.2.0-beta.1", "0.2.0", "0.3.0-beta.1")]
        self.assertEqual(release.previous_tag(tags, "0.2.0"), "firmware-v0.1.0")
        self.assertEqual(release.previous_tag(tags, "0.3.0-beta.1"), "firmware-v0.2.0")
        self.assertIsNone(release.previous_tag(tags, "0.1.0"))

    def test_changelog(self):
        text = release.changelog(["feat: a", "fix(ui): b", "docs: c", "wip", "feat!: d"])
        self.assertEqual(
            text,
            "## Nicht abwärtskompatibel\n- d\n\n## Neu\n- a\n\n## Behoben\n- b\n\n## Sonstiges\n- c\n",
        )


class Signing(unittest.TestCase):
    def test_message_is_the_one_the_firmware_checks(self):
        # The same literal is in firmware/test_host/test_ota.c.
        self.assertEqual(
            release.ota_message("tdeck", "0.2.0", "0.1.0", 1000, SHA),
            f"oeradio-cockpit-ota-1\ntdeck\n0.2.0\n0.1.0\n1000\n{SHA}\n".encode(),
        )
        source = (REPO / "firmware/test_host/test_ota.c").read_text()
        self.assertIn(r"oeradio-cockpit-ota-1\ntdeck\n0.2.0\n0.1.0\n1000\n", source)


class Pipeline(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.dir = pathlib.Path(directory.name)
        self.key, self.public = make_key(self.dir)
        (self.dir / "min_version").write_text("0.1.0\n")

    def package(self, version: str, built: str | None = None, key=None) -> pathlib.Path:
        out = self.dir / "releases" / version
        build = make_build(self.dir, built or version)
        with contextlib.redirect_stdout(io.StringIO()):
            release.package(argparse.Namespace(
                version=version, key=key or self.key, public_key=self.public,
                min_version_file=self.dir / "min_version",
                build=[f"touchdown={build}"], out=out))
        return out

    def test_package_and_site(self):
        for version in ("0.1.0", "0.2.0-beta.1"):
            self.package(version)
        web = self.dir / "web"
        (web / "static").mkdir(parents=True)
        (web / "static" / "index.html").write_text("page")
        out = self.dir / "site"
        with contextlib.redirect_stdout(io.StringIO()):
            release.site(argparse.Namespace(releases=self.dir / "releases", web=web,
                                            url="https://example.org/", out=out))
        stable = json.loads((out / "ota/stable.json").read_text())["boards"]["touchdown"]
        beta = json.loads((out / "ota/beta.json").read_text())["boards"]["touchdown"]
        self.assertEqual((stable["version"], beta["version"]), ("0.1.0", "0.2.0-beta.1"))
        app = out / stable["url"].removeprefix("https://example.org/")
        self.assertEqual(app.stat().st_size, stable["size"])

        # What the device does: verify the signature over the announced values.
        signature = self.dir / "sig"
        signature.write_bytes(base64.b64decode(stable["sig"]))
        message = release.ota_message("touchdown", "0.1.0", "0.1.0", stable["size"], stable["sha256"])
        verify = ["openssl", "dgst", "-sha256", "-verify", str(self.public),
                  "-signature", str(signature)]
        self.assertEqual(subprocess.run(verify, input=message, capture_output=True).returncode, 0)
        other = message.replace(b"0.1.0", b"9.9.9", 1)
        self.assertNotEqual(subprocess.run(verify, input=other, capture_output=True).returncode, 0)

        flasher = json.loads((out / "manifest-stable.json").read_text())
        self.assertEqual(flasher["builds"][0]["chipFamily"], "ESP32")
        for part in flasher["builds"][0]["parts"]:
            self.assertTrue((out / part["path"]).is_file(), part)

    def test_refuses_a_foreign_key(self):
        other, _ = make_key(self.dir, "other")
        with self.assertRaises(SystemExit):
            self.package("0.1.0", key=other)

    def test_refuses_a_build_of_another_version(self):
        with self.assertRaises(SystemExit):
            self.package("0.2.0", built="0.1.0")


if __name__ == "__main__":
    unittest.main()
