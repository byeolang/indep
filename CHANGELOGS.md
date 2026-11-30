# Changelog

All notable changes to this repository will be documented in this file.

## v0.1.2
indep adds smap, an insertion ordered map over a chosen container, and its
fsystem API now takes std::filesystem::path. Several fsystem fixes landed,
and smap's iterator builds with gcc. Build information again carries the
version name and the commit hash of the project that builds indep.

+ feat(helper): add smap, an insertion ordered map over a chosen container
+ refactor(fsystem): use std::filesystem::path in the API
- fix(fsystem): drop the next() rewrite
- fix(fsystem): apply review feedback
- fix(fsystem): let find() take a plain file path
- fix(helper): let smap's iterator build with gcc
- fix(indep): restore version name and commit hash in build information

## v0.1.1
+ add `process` to handle child process

## v0.1.0
+ Initial standalone `indep` repository.
+ Initial repository layout, build setup, and documentation.

## Pre-split history

Before this repository was created, indep-related development happened inside the main `byeol` and `stela` repository.

That earlier history is not reproduced here in full.
Please refer to the `byeol` repository for detailed pre-split changelog entries, design context, and implementation history.
