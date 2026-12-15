"""Exercise release planning and atomic pushes against a disposable local remote."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path
from release import git, plan

script = Path(__file__).resolve().with_name("release.py")


def commit(path, content, message):
    Path(path).write_text(content)
    git("add", path)
    git("commit", "-m", message)


def publish():
    subprocess.run([sys.executable, str(script), "--publish"], check=True)


with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    os.chdir(root)
    git("init", "--bare", "remote.git")
    git("init", "-b", "master", "repo")
    os.chdir("repo")
    git("config", "user.name", "Test")
    git("config", "user.email", "test@example.org")
    git("remote", "add", "origin", str(root / "remote.git"))
    gh = root / "gh"
    gh.write_text('#!/bin/sh\n[ "$2" = view ] && exit 1\necho "$@" >> ../calls\n')
    gh.chmod(0o755)
    os.environ["PATH"] = str(root) + os.pathsep + os.environ["PATH"]
    commit("library.properties", "version=1.1.0\n", "old metadata")
    git("tag", "1.1.1")
    commit("library.properties", "version=1.2.0\n", "initial release")
    git("push", "origin", "master")
    publish()
    assert "release create 1.2.0 --verify-tag" in (root / "calls").read_text()
    assert git("ls-remote", "origin", "refs/tags/1.2.0").startswith(git("rev-parse", "HEAD"))
    commit("README.md", "docs", "update docs")
    assert plan() == (None, None)
    Path("src").mkdir()
    for message, expected in [("fix: bounds", "1.2.1"),
                              ("Merge pull request\n\nfeat(spi): mode", "1.3.0"),
                              ("feat!: change API", "2.0.0")]:
        commit("src/test.cpp", message, message)
        git("push", "origin", "master")
        assert plan()[0] == expected
        publish()
        assert git("show", expected + ":library.properties") == "version=" + expected
        assert git("ls-remote", "origin", "refs/heads/master").startswith(git("rev-parse", expected))
    print("Release checks passed")
