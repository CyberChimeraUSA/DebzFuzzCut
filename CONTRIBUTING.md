# Contributing to DebzFuzzCut

Thanks for your interest in contributing! This guide covers the basics.

## Reporting bugs and requesting features

- Search [existing issues](https://github.com/CyberChimeraUSA/DebzFuzzCut/issues) first.
- Open a new issue with a clear title and, for bugs:
  - What you expected vs. what happened
  - Steps to reproduce
  - Your OS, compiler, and project version or commit
  - Relevant logs or config (remove anything sensitive)

## Submitting a pull request

1. **Fork** the repository and clone your fork.
2. **Create a branch** from `main`:
   ```
   git checkout -b fix/short-description
   ```
3. **Make your changes.** Keep each PR focused on one thing.
4. **Build and test** locally (see below).
5. **Commit** with a clear message describing what and why.
6. **Push** to your fork and **open a pull request** against `main`.
7. In the PR description, explain the change and link the related issue (e.g. `Fixes #42`).

For anything large, please open an issue first so we can agree on the approach before you invest time.

## Building and testing

Reference README: [Build and Test](README.md)

Dependencies are fetched and built automatically by CMake, so no extra setup is needed.

## Guidelines

- Follow the existing code style.
- Add or update tests for behavior changes.
- Update documentation and `CHANGELOG.md` if your change affects users or configuration.
- Don't commit build outputs, binaries, or third-party source. Dependencies are declared in CMake.

## Review process

A maintainer will review your PR, and may ask for changes. Small, focused PRs get reviewed fastest. Once approved and CI passes, a maintainer will merge it.

## License

By contributing, you agree that your contributions will be licensed under the project's license (see `LICENSE`).

## Conduct

Be respectful and constructive.
