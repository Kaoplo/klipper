# GitHub Actions

Branch pushes, pull requests and manual dispatch run these workflows independently. On a `v*` tag push, Build calls Tests and Lint as reusable workflows for the same commit. Only the draft job gets repository write access. It waits for both builds and both checks, then prepares a [draft release](../../docs/distribution.md#draft-releases) for manual publication.

| Workflow | Responsibility |
| --- | --- |
| [Build](build.yml) | Build native Arch Linux and AppImage packages in parallel. Upload matching source and binary artifacts for each job. |
| [Tests](tests.yml) | Configure, compile and run the [CTest suites](../../tests/README.md). |
| [Lint](lint.yml) | Check C++ with clang-format and clang-tidy and packaging scripts with ShellCheck. |

## Avoiding duplicate runs

On pushes to a non-default branch, each workflow calls [check-pr.yml](check-pr.yml) before starting its main jobs. It queries open PRs with read-only access. A matching repository, branch and head commit means the PR run handles the work. Look for its results and artifacts on the **pull_request** run. The **push** run still appears in Actions with the lookup and skipped jobs.

If the lookup fails or the commit differs, the push jobs run. The default branch, pull requests (including forks), manual runs and release tags bypass the lookup. Opening a PR after an earlier push build starts a fresh check of the proposed merge. If merge conflicts prevent a PR run, resolve them or use **Run workflow** on the branch to test it directly.

## Build cache

The AppImage cache key includes the runner architecture, builder package fingerprint and contents of the common and AppImage packaging directories. A hit reuses private dependencies. The job still builds Klipper and verifies the distribution.

See [distribution](../../docs/distribution.md#github-actions-builds) for artifact names and retention, or [development](../../docs/development.md#checks) for local checks.
