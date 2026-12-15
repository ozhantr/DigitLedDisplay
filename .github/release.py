"""Run without arguments for a dry run. Only --publish writes to GitHub."""
import argparse
import re
import subprocess
from pathlib import Path


def git(*args):
    return subprocess.check_output(["git", *args], text=True).strip()


def version(value):
    if not re.fullmatch(r"(?:0|[1-9]\d*)(?:\.(?:0|[1-9]\d*)){2}", value):
        raise ValueError(f"Invalid version {value}")
    return tuple(map(int, value.split(".")))


def plan():
    props = Path("library.properties").read_text()
    raw, = re.findall(r"^version=(.*)$", props, re.M)
    current = version(raw)
    tags = git("tag", "--list").splitlines()
    latest = max((t for t in tags if re.fullmatch(r"\d+\.\d+\.\d+", t)), key=version)
    if current > version(latest):
        return raw, None
    if current != version(latest):
        raise ValueError("Resolve the library version mismatch before publishing")
    if git("rev-parse", latest + "^{}") == git("rev-parse", "HEAD"):
        return raw, None  # Retry a release after its tag was pushed.
    if not git("diff", "--name-only", latest, "HEAD", "--", "src", "library.properties"):
        return None, None
    messages = git("log", "--format=%B", latest + "..HEAD")
    major, minor, patch = current
    if re.search(r"^(?:[a-z]+(?:\([^)]+\))?!:|BREAKING[ -]CHANGE:)", messages, re.M):
        tag = f"{major + 1}.0.0"
    elif re.search(r"^feat(?:\([^)]+\))?:", messages, re.M):
        tag = f"{major}.{minor + 1}.0"
    else:
        tag = f"{major}.{minor}.{patch + 1}"
    return tag, re.sub(r"^version=.*$", "version=" + tag, props, flags=re.M)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--publish", action="store_true")
    args = parser.parse_args()
    tag, props = plan()
    print("Release candidate:", tag or "none")
    if not args.publish or not tag:
        return
    if git("status", "--porcelain"):
        raise RuntimeError("Expected a clean checkout")
    if git("ls-remote", "origin", "refs/heads/master").split()[0] != git("rev-parse", "HEAD"):
        raise RuntimeError("A newer master commit must pass CI first")
    if props:
        Path("library.properties").write_text(props)
        git("add", "library.properties")
        git("-c", "user.name=github-actions[bot]", "-c",
            "user.email=41898282+github-actions[bot]@users.noreply.github.com",
            "commit", "-m", "Release " + tag)
    if tag not in git("tag", "--list").splitlines():
        git("tag", tag)
        refs = ["HEAD:refs/heads/master"] if props else []
        git("push", "--atomic", "origin", *refs, "refs/tags/" + tag)
    if subprocess.run(["gh", "release", "view", tag], stdout=subprocess.DEVNULL).returncode:
        subprocess.run(["gh", "release", "create", tag, "--verify-tag", "--generate-notes",
                        "--title", "DigitLedDisplay " + tag], check=True)


if __name__ == "__main__":
    main()
