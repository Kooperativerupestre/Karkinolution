import subprocess
from pathlib import Path

import typer

from karkinolution.paths import complete
from karkinolution.presets import (
    DEFAULT_PRESET,
    find_repo_root,
    load_configure_presets,
    resolve_preset,
)
from karkinolution.setup.checks import Problem, run_checks


def report(problems: list[Problem]) -> None:
    for problem in problems:
        typer.echo(f"Problem: {problem.message}\n  Fix: {problem.fix}", err=True)


def configure_git_hooks(root: Path) -> None:
    expected: str = ".githooks"

    current = subprocess.run(
        ["git", "config", "--local", "--get", "core.hooksPath"],
        cwd=root,
        capture_output=True,
        text=True,
        check=False,
    )

    hooks_path: str | None = (
        current.stdout.strip() if current.returncode == 0 and current.stdout is not None else None
    )

    if not hooks_path:
        result = subprocess.run(
            ["git", "config", "--local", "core.hooksPath", expected],
            cwd=root,
            check=False,
        )

        if result.returncode != 0:
            typer.echo("Warning: failed to configure git core.hooksPath", err=True)
            return
        typer.echo(f"Git hooks configured (core.hooksPath = {expected})")

    elif hooks_path == expected:
        typer.echo(f"Git hooks already configured (core.hooksPath = {expected})")
    else:
        typer.echo(
            f"Warning: git core.hooksPath is set to '{hooks_path}', expected '{expected}'. Leaving unchanged",
            err=True,
        )


def configure(preset: str = DEFAULT_PRESET) -> None:
    root = find_repo_root()
    resolved = resolve_preset(preset, load_configure_presets(root))

    problems = run_checks(root, resolved)
    if problems:
        report(problems)
        raise typer.Exit(code=1)

    typer.echo(f"Environment OK. Configuring preset '{preset}'.")

    configure_git_hooks(root)

    result = subprocess.run(["cmake", "--preset", preset], cwd=root, check=False)
    if result.returncode != 0:
        raise typer.Exit(code=result.returncode)

    complete()
