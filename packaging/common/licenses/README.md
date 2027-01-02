# Ubuntu license inventory

[ubuntu.tsv](ubuntu.tsv) maps Ubuntu **source package names** to primary license expressions, separated by a tab. [redistribution.py](../redistribution.py) stops if a staged library maps to an unreviewed source package.

Check the exact source revision and Debian copyright file before adding a row. Keep the full notices with the build, including exceptions and licenses for individual files. See the [license review](../../../docs/redistribution.md#license-review).
