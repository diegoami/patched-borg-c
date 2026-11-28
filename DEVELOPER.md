# Developing patched-borg-c

This fork integrates validated C Borg and Angband fixes and maintains local
Borg improvements. Reusable native C defect reports and proposals belong in
[neo-angband-tracker](https://github.com/diegoami/neo-angband-tracker/issues).
This repository tracks adoption and product changes. See [ADOPTION.md](docs/ADOPTION.md),
[UPSTREAM.md](UPSTREAM.md) and the [patch ledger](patches/README.md).

## Clone and verify

```sh
git clone https://github.com/diegoami/patched-borg-c.git
cd patched-borg-c
git worktree add -b task/my-change ../patched-borg-c-work main
cd ../patched-borg-c-work
sudo apt install git python3 cmake build-essential libx11-dev perl util-linux
flock /tmp/angband-validation.lock python3 tools/verify-native.py
```

See [native verification](docs/VERIFICATION.md) for the gate, before/after and
negative controls, the regression matrix and mode coverage. Follow Angband's
[contribution and C style guide](CONTRIBUTING.md) and [licence](docs/copying.rst).

After the native gate, `./start-borg.sh BorgPlay` opens a named X11 game and
`./run-borg-headless.py BorgPlay --turns 10000` runs a named game without X11.
Use `--help` for their options.

## Tooling and evidence

- Keep the release builder, native build gate, observer interfaces and
  patch-specific verifiers with the source they build and validate.
- For fresh seeded headless runs, use
  [Angband Tooling](https://github.com/diegoami/angband-tooling). It also
  provides a standalone viewer for retained C recording frames.
  Existing launchers and their dependencies are documented in the
  [native toolkit guide](docs/measurement/REPLAY-TOOLKIT.md).
- Browse curated death investigations in
  [Borg Cemetery](https://github.com/diegoami/borg-cemetery/tree/main/deaths).
- Use [Borg Zoo](https://github.com/diegoami/borg-zoo) for cross-build cohorts.

## Release maintenance

`python3 tools/make-release.py --ref TAG --version TAG --out DIR` builds a
release's patch, source and Linux binary archives. Use the tool from the tag's
own checkout to reproduce an existing release. The manual `release` workflow
uses that tag's tooling and `docs/releases/<tag>.md` from main. Published asset
names and checksums are part of the release.

The working rules are in [AGENTS.md](AGENTS.md), [RULES.md](RULES.md) and
[PLAN.md](PLAN.md). See
[checkpoint #1](https://github.com/diegoami/patched-borg-c/issues/1) for live ownership.
