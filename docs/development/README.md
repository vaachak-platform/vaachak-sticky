---
title: Development
nav_order: 2
has_children: true
---

# Development Docs

This section contains technical information for building, testing, and understanding Vaachak for reTerminal Sticky and the CrossInk code it is built on.
It is written for software developers who may be new to embedded development.

- [Getting Started](./getting-started.md)
- [Architecture Overview](./architecture.md)
- [Testing and Debugging](./testing-debugging.md)
- [Icon Libraries](./icons.md)
- [Font Development and Conversion](./font-development.md)
- [Dictionary Development Guide](../dictionary-development.md)
- [File formats](../file-formats.md)
- [Web server endpoints](../webserver-endpoints.md)
- [Plugin Development Guide](./plugin-development.md)

If you are new, start with [Getting Started](./getting-started.md).

## Releasing

1. Update `CHANGELOG.md`, add `docs/releases/v<version>.md`, and set `version` under `[crossink]` in `platformio.ini`.
2. After the pull request merges, publish a GitHub release tagged `v<version>` from `main`.
3. The **Release** workflow builds the `sticky` environment and attaches `firmware-sticky-v<version>.bin` and `SHA256SUMS.txt` to the release. **Settings › System › Check for Updates** on the Sticky downloads that file.
