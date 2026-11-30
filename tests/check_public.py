"""Check public-file hygiene, local Markdown links, YAML syntax and frame tables.

This helps review; it does not replace manual review of logs/photos or secrets.
"""
from pathlib import Path
import hashlib
import re
import subprocess
import sys

import yaml

ROOT = Path(__file__).resolve().parents[1]

# Explicitly reviewed cropped screenshot; any change requires a new visual review.
# Only the Venmar card is visible; no EXIF, network/household identifiers or sidebar.
APPROVED_IMAGES = {
    "docs/images/home-assistant-card.fr.jpg": "bad4f1a0f236b84f018255b8e3386709497c760cf4d29de309eef69be6b1c2eb",
}


class ExampleLoader(yaml.SafeLoader):
    pass


def local_tag(loader, _suffix, node):
    if isinstance(node, yaml.ScalarNode):
        return loader.construct_scalar(node)
    if isinstance(node, yaml.SequenceNode):
        return loader.construct_sequence(node)
    return loader.construct_mapping(node)


ExampleLoader.add_multi_constructor("!", local_tag)
try:
    listing = subprocess.check_output(
        ["git", "ls-files", "-z"], cwd=ROOT, stderr=subprocess.DEVNULL
    ).decode().split("\0")
    files = [ROOT / name for name in listing if name]
except (OSError, subprocess.CalledProcessError):
    files = [p for p in ROOT.rglob("*") if p.is_file() and ".git" not in p.parts]
if not files:
    files = [p for p in ROOT.rglob("*") if p.is_file() and ".git" not in p.parts]

errors = []
private_network = re.compile(
    r"\b(?:192\.168\.\d{1,3}\.\d{1,3}|10\.\d{1,3}\.\d{1,3}\.\d{1,3}|"
    r"172\.(?:1[6-9]|2\d|3[01])\.\d{1,3}\.\d{1,3})\b"
)
mac = re.compile(r"\b(?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}\b")
for file in files:
    rel = file.relative_to(ROOT).as_posix()
    if rel in APPROVED_IMAGES:
        raw = file.read_bytes()
        if not raw.startswith(b"\xff\xd8\xff") or hashlib.sha256(raw).hexdigest() != APPROVED_IMAGES[rel]:
            errors.append(f"Screenshot changed; manual privacy review required: {rel}")
        continue
    if file.name == "secrets.yaml" or file.suffix.lower() in {".log", ".csv", ".pcap", ".jsonl", ".bin", ".elf"}:
        errors.append(f"Private/build file must not be tracked: {rel}")
        continue
    try:
        text = file.read_text(encoding="utf-8")
    except UnicodeError:
        errors.append(f"Unexpected binary asset; review separately: {rel}")
        continue
    if private_network.search(text) or mac.search(text):
        errors.append(f"Possible network/radio identifier: {rel}")
    if re.search(r"(?:gh[pousr]_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,}|-----BEGIN [A-Z ]*PRIVATE KEY-----)", text):
        errors.append(f"Possible secret material: {rel}")
    if file.suffix in {".yml", ".yaml"} or file.name.endswith(".yaml.example"):
        try:
            list(yaml.load_all(text, Loader=ExampleLoader))
        except yaml.YAMLError as exc:
            errors.append(f"Invalid YAML {rel}: {exc}")
    if file.suffix == ".md":
        for target in re.findall(r"\]\(([^)]+)\)", text):
            if target.startswith(("http:", "https:", "mailto:", "#")):
                continue
            local = target.split("#", 1)[0]
            if local and not (file.parent / local).exists():
                errors.append(f"Broken local link in {rel}: {target}")

protocol_doc = (ROOT / "docs/PROTOCOL.md").read_text(encoding="utf-8")
frames = re.findall(r"`(01 10 01 01 05 40 01 00 01 (?:[0-9A-F]{2} ){2}04)`", protocol_doc)
if len(frames) != 4:
    errors.append("Expected four documented duration frames")
for frame in frames:
    data = bytes.fromhex(frame)
    if len(data) != data[4] + 7 or sum(data[1:-1]) % 256 != 0:
        errors.append(f"Invalid documented checksum/length: {frame}")

if errors:
    print("\n".join(errors))
    sys.exit(1)
print(f"Public-file checks passed: {len(files)} files; YAML, local links and four frame checksums valid.")
