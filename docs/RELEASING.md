# Making a release

A release consists of the files of its last release candidate (RC). Nothing is built again: the RC which was tested is
copied and renamed. That's why an RC already has the final version, and "RC" is only in the tag, the download folder and
the file names. The commit, shown by `--version` (Linux and Windows) and in the About window, tells the builds apart.

What a push to GitHub builds and uploads:

| Pushed | Build |
|---|---|
| tag `1.11.0-RC1` | yes, to `Builds/1.11.0-RC1` |
| branch `release/...`, e.g. `release/1.11` | no |
| tag `1.11.0`, or any other tag | no |
| any other branch (`master`, `feature/...`, `bugfix/...`) | yes, to `Builds/<branch>` |

## 1. Prepare

- Make the release branch, e.g. `release/1.11`. Only the prefix `release/` keeps its pushes from being built and uploaded.
  The next version of `master` is set separately.
- Set the final version in `build_data/VERSION`: `DDB_VERSION=1.11.0`. It stays the same until the release is out.
- Finish the `ChangeLog` and the translations. They are part of the packages, so a later change needs another RC.

## 2. Release candidate

Tag the commit, and push the tag (uppercase `RC`, a number without zeros in front):

```
git tag 1.11.0-RC1
git push origin 1.11.0-RC1
```

This starts all release builds. They upload to
[Builds/1.11.0-RC1](https://sourceforge.net/projects/deadbeef/files/Builds/) on SourceForge:

- The files have `-RC1` at the end of their names.
- Each build adds a list with the commit and the checksums (`SHA256SUMS-...`) when it has uploaded everything.
- The Debian and Arch packages and the portable Linux archives get the number of the RC as their revision: RC2 is
  `1.11.0-2`, an update of `1.11.0-1`.

The builds fail if the version in `build_data/VERSION` isn't the one of the tag.

If something has to be fixed: commit it on the release branch, and tag the next number. Don't move a tag.

## 3. Release

Start the workflow "Promote RC to Release" on GitHub: Actions, Promote RC to Release, Run workflow, and enter the tag of the
RC. It is never started by itself.

1. First leave "Dry run" on: the files are only checked.
2. Then run it with "Dry run" off.

It runs `ci_scripts/promote_rc.sh`, which

- checks that the RC is complete, that all files match the checksums, and that they were built from the tagged commit
- stops if this version was released already
- copies the files to `Builds/1.11.0`, without `-RC2` in the names
- puts the tag `1.11.0` on the commit of the RC

If the workflow fails, nothing is published, and it can be run again.

The website and the announcements are not part of it. The links to the Debian, Arch and portable Linux packages have the
number of the last RC, e.g. `deadbeef-static_1.11.0-2_amd64.deb`.
