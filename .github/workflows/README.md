# GitHub Actions

Branch pushes, pull requests and manual dispatch run these workflows independently. On a `v*` tag push, Build calls Tests and Lint as reusable workflows for the same commit. Only the draft job gets repository write access. It waits for both builds and both checks, then prepares a [draft release](../../docs/distribution.md#draft-releases) for manual publication.

| Workflow | Responsibility |
| --- | --- |
| [Build](build.yml) | Build native Arch Linux and AppImage packages in parallel. Upload matching source and binary artifacts for each job. |
| [Tests](tests.yml) | Configure, compile and run the [CTest suites](../../tests/README.md). |
| [Lint](lint.yml) | Check C++ with clang-format and clang-tidy and packaging scripts with ShellCheck. |

The AppImage cache key includes the runner architecture, builder package fingerprint and contents of the common and AppImage packaging directories. A hit reuses private dependencies. The job still builds Klipper and verifies the distribution.

See [distribution](../../docs/distribution.md#github-actions-builds) for artifact names and retention, or [development](../../docs/development.md#checks) for local checks.
