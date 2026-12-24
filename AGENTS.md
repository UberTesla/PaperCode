# AGENTS.md — PaperCode Rules

These rules apply across the PaperCode repository.

- **Relative Paths:** Use relative paths everywhere in code, configs, build scripts, and docs (no hardcoded absolute paths).
- **Versioning:** Use SemVer starting at `0.1.0` for new modules and milestones (e.g. the web emulator). Never increment the major version unless explicitly instructed.
- **User-Delegated Tooling:** Never automatically run builds, package installs, compilers, dev servers, tests, or linters. Always provide the exact manual commands for the user to run.
- **Git Discipline:** Suggest a concise commit message after every completed code change. Do not run `git commit` or `git push` unless explicitly asked.
- **Hardware Isolation:** Keep display and platform drivers decoupled behind `src/hal/` interfaces. Keep the `T5-ePaper-S3-Pro` hardware build target intact and unaffected when working on `emulator/`.
- **Scope Discipline:** Keep emulator code isolated under `emulator/` and preserve existing firmware behavior outside explicitly requested changes.
