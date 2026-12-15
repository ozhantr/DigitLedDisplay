# Releases

A push to master runs host tests and all four board builds first. Only the release job can write repository contents. PRs and manual test runs cannot publish.

For changes to src/ or library.properties, use these PR titles and retain them in the merge commit:

- `fix: ...` or unclassified code change → patch
- `feat: ...` → minor
- `feat!: ...` or a `BREAKING CHANGE:` footer → major

The highest change since the last numeric tag wins. A higher explicit version in library.properties takes precedence. Documentation alone does not trigger a new version. Run `python3 .github/release.py` in a full checkout with tags to preview the version.

The job pushes the version commit and numeric tag together, then creates a GitHub Release with generated notes. If the release step fails after tagging, rerun the failed job for the tagged master commit. Never move a published tag. Check the Arduino Library Manager index separately before announcing availability.
