# Optional runtime source archives

Leave this folder empty apart from the README and ignore rules for a normal build. The [Dockerfile](../../Dockerfile) downloads missing archives.

To reuse a download, place it here with the exact filename in [runtime.tsv](../runtime.tsv). The builder checks its SHA-256 before extraction. A mismatched local file stops the build. Replace that file with the matching archive or move it out of this directory to fetch it again.

Git ignores local archives. Docker copies this directory into the build, so keep unrelated files elsewhere.
