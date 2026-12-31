# Importer golden fixture

`lamaraw-dev import-cameras` is checked against this miniature LibRaw and
RAWmakase tree. The expected TOML is in `golden/`. The fixture is synthetic
and is not a camera photo.

Regenerate the golden files only when the importer output is intentionally
changed, and only after confirming the full pinned-tree import still matches
the previous importer output.
