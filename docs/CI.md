# CI and bounded drafting

## Required pull-request checks

`.github/workflows/repo-ci.yml` runs for pull requests and pushes to `main`.
The stable aggregate check is **`repo-ci / required`**. It requires the static
checks, actionlint workflow validation, focused pipeline tests, measured-data
consistency validation, and—when the 2.06 sources, dependencies, symbols, or
target/baseline data or gate tools change—the exact DOSBox instruction gate.
These checks run as independent Actions jobs; the aggregate job fails unless
each applicable job succeeds.

The separate manual `worker-lane` workflow runs only when dispatched from
`main` and publishes only to `worker/<lane>`, with a 40-draft cap. The cap is
validated without arithmetic overflow, and the worker branch name is checked
with Git's ref validator. Its checkout does not persist Git credentials;
provider secrets and the write token are available only to the worker script
step, not checkout, Python setup, or package installation.

The DOSBox gate uses the checksum-pinned DJGPP 2.8.1 and DOSBox-Staging assets
and checks the measured 2.06 baseline of 616 symbols: 299 engine functions,
all 299 matched, zero mismatches, and 317 symbols not present in the object
set. CI pins all four counts so deleting symbols or changing their
classification cannot shrink the denominator and still pass. It runs nightly
and can also be started manually. Other engine versions are deliberately not
included in this strict baseline: their current measurements include known
mismatches and build blockers.

The public repository currently has no rulesets, auto-merge is disabled, and
this session cannot administer branch protection. A maintainer must configure
`main` protection to require a pull request and `repo-ci / required`, require
the branch to be up to date, and block force-pushes and deletion before relying
on this check as a merge gate. Do not enable bypasses that let a merge skip the
required check. The current pipeline does not automatically merge or publish
source patches.

## Scheduled provider drafting

`.github/workflows/scheduled-drafts.yml` runs once daily on `main` and can be
started manually from `main`. It selects one task at a time from the first 40
2.06 entries in `research/work_queue.json` that are marked as measured
mismatches. Selection rotates deterministically by workflow run number. Each
run is capped at one function, one worker, one provider attempt per provider,
and 15 minutes of drafting time.

The provider keys are exposed only to the drafting step. Pull-request checks,
the DOSBox build, artifact upload, and other steps do not receive them. The
job uses read-only repository permissions, writes drafts only under the
runner's temporary directory, and uploads them as a 14-day artifact. Drafts
are untrusted suggestions: they are not added to the repository, compiled,
opened as pull requests, or merged. No provider key is copied into the artifact
intentionally; nevertheless, GitHub secrets are available to the process while
that step runs, and repository writers can change workflow code. Rotate any
key that has previously been exposed outside GitHub.

If no configured provider key exists, the drafting step fails explicitly.
Provider errors and low-quality or nonmatching output do not change source
files or the task queue. The scheduled job does not claim that a draft is
correct.

## Auto-merge boundary

Auto-merge is not safe or enabled yet. The session reports repository
`allow_auto_merge: false`, no rulesets, and cannot read or change branch
protection through its GitHub integration. More importantly, the existing
candidate-acceptance tooling still needs portable paths and a source-diff check
that proves a candidate changes exactly one function. Until those prerequisites
are implemented and verified, drafts remain artifacts for human review and
all source changes must use ordinary pull requests.
