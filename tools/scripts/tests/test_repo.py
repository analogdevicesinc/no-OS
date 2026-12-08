# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import pytest

from no_os_tools.errors import RepoNotFoundError
from no_os_tools.repo import find_repo_root, find_root_from, is_repo_root


def test_is_repo_root(fake_repo, tmp_path):
    assert is_repo_root(fake_repo)
    assert not is_repo_root(tmp_path)


def test_find_root_from_walks_up(fake_repo):
    deep = fake_repo / "projects" / "alpha" / "boards" / "basic"
    assert find_root_from(deep) == fake_repo
    assert find_root_from(deep / "maxboard.conf") == fake_repo


def test_find_root_from_none(tmp_path):
    assert find_root_from(tmp_path) is None


def test_explicit_root_wins(fake_repo, tmp_path):
    other = tmp_path / "elsewhere"
    other.mkdir()
    assert find_repo_root(str(fake_repo), hint=other, cwd=other) == fake_repo


def test_explicit_root_must_be_a_repo(tmp_path):
    with pytest.raises(RepoNotFoundError, match="not a no-OS repository root"):
        find_repo_root(str(tmp_path))


def test_hint_before_cwd(fake_repo, tmp_path):
    from conftest import make_repo

    other = make_repo(tmp_path / "other")
    hint = fake_repo / "tools" / "scripts" / "no_os_build.py"
    assert find_repo_root(hint=hint, cwd=other) == fake_repo


def test_cwd_used_without_hint(fake_repo):
    assert find_repo_root(cwd=fake_repo / "projects") == fake_repo


def test_falls_back_to_package_location(tmp_path):
    # The package lives inside the real checkout, so an unrelated CWD still
    # resolves to it (source-tree / editable installs).
    from conftest import REPO_ROOT

    assert find_repo_root(cwd=tmp_path) == REPO_ROOT


def test_not_found(tmp_path, monkeypatch):
    import no_os_tools.repo as repo

    monkeypatch.setattr(repo, "__file__", str(tmp_path / "x.py"))
    with pytest.raises(RepoNotFoundError, match="Could not find no-OS repo root"):
        repo.find_repo_root(cwd=tmp_path)
