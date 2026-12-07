# Visual testing

Every story is a test. The `test` command draws each story in each of its test modes and runs two
checks on that one image: a smoke test and a snapshot test. Because a software rasterizer draws
the images (see [Determinism](determinism.md)), a passing baseline matches pixel for pixel, and
a changed image means a changed component or changed args, not noise.

The examples use the demo storybook; replace `demo_storybook` with your storybook's executable.

```sh
cmake --preset dev-headless
cmake --build --preset dev-headless
build/dev-headless/examples/demo/storybook/demo_storybook test
```

## The two checks

| Kind | Passes when |
| --- | --- |
| `smoke` | The story renders without a failed assertion or exception, nothing is logged at `warn` level or above (story warnings from `ctx.Log`, Dear ImGui usage errors it recovered from, such as a missing `PopID()`), and at least one vertex is drawn. |
| `snapshot` | The image matches the story's baseline for the mode, within the tolerance. |

A test case is one story, one mode and one kind. Stories run in registry order, then modes, then
kinds, so a run always lists its cases in the same order.

### Which modes

1. `test --modes ...` or any axis flag (`--theme`, `--accent`, `--density`, `--locale`,
   `--scale`, `--viewport`): exactly those modes, for every story.
2. Otherwise, a story's own `.modes`, if it has any.
3. Otherwise, `defaultModes` from `dearstorybook.json`.
4. Without that key: `dark`, `light`, `dark,compact`, `dark,spacious`, `dark,150`, `dark,200`.

Modes that share a mode id, and would therefore share a baseline, run once. The syntax is in
[Modes and the host adapter](modes-and-host-adapter.md#mode-matrices).

## Running the tests

```sh
demo_storybook test                                   # every story, every test mode
demo_storybook test --filter 'Display/*'              # globs on ids and title paths
demo_storybook test --filter 'display-status-badge--*,*--default'
demo_storybook test --kinds smoke                     # smoke tests only
demo_storybook test --modes light,compact --modes dark,200
demo_storybook test --theme dark,light --scale 100,150
demo_storybook test --fail-fast                       # stop at the first problem
```

`--filter` takes comma-separated globs: `*` matches any run of characters (`/` included), `?`
one character, ASCII letters ignore case. A filter that matches no story is an error (exit code
3). Every option is listed in [Command line](cli.md#test).

One line per case, then a summary:

```text
PASS     smoke     display-status-badge--warning  dark,normal,100
PASS     snapshot  display-status-badge--warning  dark,normal,100
PASS     smoke     display-status-badge--warning  light,normal,100
PASS     snapshot  display-status-badge--warning  light,normal,100
...
PASSED: 14 cases, 14 passed in 11 ms
```

A failing case explains itself on indented lines and names its evidence images:

```text
FAIL     snapshot  display-status-badge--default  dark,normal,100
                   1240 pixels differ (14.81% of 8372); 0 allowed
                   actual: /work/dear-story-book/dsb-out/display-status-badge--default/dark-normal-100.actual.png
                   diff: /work/dear-story-book/dsb-out/display-status-badge--default/dark-normal-100.diff.png
FAILED: 1 case, 0 passed, 1 failed in 4 ms
```

The status column is coloured only when stdout is a terminal, `NO_COLOR` is not set and `TERM`
is not `dumb`. `--json` prints the whole run as JSON instead.

### Statuses

| Status | Label | Fails the run | Meaning |
| --- | --- | --- | --- |
| passed | `PASS` | no | The check passed. A message such as "Within tolerance: ..." may say what was tolerated. |
| failed | `FAIL` | yes | The check found a problem with the story. |
| missing-baseline | `MISSING` | yes | There is no baseline for this story and mode yet. |
| updated | `UPDATED` | no | `--update-baselines` wrote the baseline. |
| skipped | `SKIP` | no | Not compared, e.g. a story whose snapshot options skip it. |
| error | `ERROR` | yes | The check could not run: an invalid mode, an unreadable baseline, or a snapshot of a story that failed to render. |

Problems never abort a run; each becomes a case, so a report is always complete.

### Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Every case passed, was skipped or was updated. |
| 1 | A case failed, missed its baseline or had an error. |
| 2 | The command line is wrong (unknown option, `--kinds` with an unknown kind). |
| 3 | The run could not start (no story matches the filter, the storybook has no stories, an invalid mode, a bad config) or a report could not be written. |
| 4 | The storybook's registrations conflict. |

## Baselines

A baseline is a PNG per story and mode:

```text
<snapshotDir>/<story-id>/<mode-id>.png
```

The demo's are in `examples/demo/storybook/__snapshots__`:

```text
examples/demo/storybook/__snapshots__/display-status-badge--default/
    dark-compact-100.png
    dark-normal-100.png
    dark-normal-150.png
    dark-normal-200.png
    dark-spacious-100.png
    high-contrast-normal-100.png
    light-normal-100.png
```

Commit them to git as binary files; the repository's `.gitattributes` marks `*.png` as binary.
Content-fitted images are a few kilobytes each.

The baseline directory is, in this order:

1. `--snapshots DIR` on the command line (relative to the working directory);
2. `snapshotDir` in `dearstorybook.json` (relative to the config file);
3. the `SNAPSHOT_DIR` of `dsb_add_storybook`, which defaults to `__snapshots__` next to the
   `CMakeLists.txt` that defines the storybook;
4. `__snapshots__` in the project root, for a program built without `dsb_add_storybook`.

### Creating and updating baselines

A new story has no baselines, so its snapshot cases are `MISSING` and the run fails. Write them
with `--update-baselines`:

```sh
demo_storybook test --update-baselines                       # every story
demo_storybook test --filter 'inputs-checkbox--*' --update-baselines
```

Update mode writes missing baselines and replaces changed ones, reporting them as `UPDATED`; it
also replaces a baseline that is not a PNG it can read, such as a damaged file or a Git LFS
pointer.
Baselines that pass, also within their tolerance, are left alone, so regenerating does not touch
files that did not really change.

`dsb_add_storybook` also creates a build target that runs the same command:

```sh
cmake --build --preset dev-headless --target demo_storybook_update_baselines
```

Review new and changed baselines as images before committing them: `git diff --stat` shows which
files changed, and the HTML report (below) shows the old and new image with the diff for every
updated case.

Two other ways to accept a change:

- The MCP tool `accept_baseline` writes one story's baseline in one mode. It is offered only when
  the server runs with `--allow-write` (see [MCP](mcp.md)).
- Without `--allow-write`, the MCP server never writes baselines and tells the agent to ask you
  to run `<storybook> test --update-baselines`.

Baselines of deleted or renamed stories, or of modes no longer tested, are not removed
automatically. Delete those directories and files by hand.

## Diffs and tolerances

The comparison follows [pixelmatch](https://github.com/mapbox/pixelmatch): each pixel is blended
over white by its alpha and converted to YIQ, and the weighted colour distance is compared with
a threshold. Pixels that look like anti-aliasing on an edge present in both images are counted
separately and, by default, tolerated. Images of different sizes always fail.

| Setting | Default | Meaning |
| --- | --- | --- |
| `threshold` | `0.1` | Per-pixel colour distance that counts as different, 0 (any change) to 1. 0.1 ignores changes the eye cannot tell apart. |
| `ignoreAntialiasing` | `true` | Anti-aliased pixels are reported but not counted. |
| `maxDiffRatio` | `0` | Share of pixels allowed to differ. |
| `maxDiffPixels` | `0` | Number of pixels allowed to differ. |

A comparison passes when at most `max(maxDiffPixels, floor(maxDiffRatio * pixels))` pixels
differ. Both default to zero: deterministic rendering should match exactly.

Set project-wide values in the `diff` section of `dearstorybook.json`:

```json
"diff": {"threshold": 0.1, "ignoreAntialiasing": true, "maxDiffRatio": 0, "maxDiffPixels": 0}
```

A story can refine them, or skip its snapshots, with `SnapshotOptions`
(see [Writing stories](writing-stories.md#snapshot-options)). Each field it sets replaces the
project's value.

The failure message counts the differing pixels:

```text
12 pixels differ (0.59% of 2048); 0 allowed
52 pixels differ (2.54% of 2048); 40 allowed; 7 anti-aliased ignored
The size changed from 139x54 to 145x54
```

### Evidence images

A failed or missing snapshot leaves images in the output directory:

```text
<outputDir>/<story-id>/<mode-id>.actual.png   what the story looks like now
<outputDir>/<story-id>/<mode-id>.diff.png     where it differs from the baseline
```

The diff image is the baseline faded to light grey, red where pixels differ and yellow where they
are anti-aliasing. The output directory is `--out DIR`, else `outputDir` from the config, else
`.dearstorybook/out` in the project root; the demo's config uses `dsb-out`, which `.gitignore`
excludes. A case that passes again, or whose baseline is accepted, deletes the evidence an earlier
run left for it, so the directory shows only what is still wrong.

The MCP tool `diff` draws one story and returns the comparison with one image that shows
baseline, actual and diff side by side.

## Reports

Both reports are written after the summary, for failing runs too.

### JUnit XML

```sh
demo_storybook test --junit dsb-out/junit.xml
```

The format CI systems read test results from:

- one `<testsuites name="DearStorybook">` with the totals;
- one `<testsuite>` per kind (`smoke`, `snapshot`);
- one `<testcase>` per case, with the story id as `classname` and the mode id as `name`;
- `<failure>` for failed cases and missing baselines (`type` is `smoke`, `snapshot` or
  `missing-baseline`), `<error>` for errors, `<skipped>` for skipped cases. The element text
  repeats the message and adds the evidence paths and, for smoke cases, the story's log.

There is no timestamp or host name, so the same run gives the same document.

### HTML

```sh
demo_storybook test --html dsb-out/report
```

writes `dsb-out/report/index.html`, one self-contained page with inline style and script, plus
copies of the images under `dsb-out/report/images/<story-id>/<mode-id>.<role>.png`: baseline,
actual and diff of a failed snapshot, the actual image of a missing baseline, and the new
baseline and diff of an updated one. The page groups the cases by story in run order, can show
all cases or only the problems, shows each case's message, metrics and log, and toggles between
baseline, actual and diff at 1x, 2x or 4x. It follows the browser's light or dark preference,
works from the file system without a server, and stays readable without script. The directory
can be archived as a whole.

## CTest

`dsb_add_storybook` registers two CTest tests per storybook, labelled `snapshot`:

| Test | Command |
| --- | --- |
| `<name>.smoke` | `<name> test --kinds smoke --out <build>/<name>-tests/smoke` |
| `<name>.snapshots` | `<name> test --kinds snapshot --out <build>/<name>-tests/snapshots --html <build>/<name>-tests/report` |

`<build>` is the build directory of the `CMakeLists.txt` that calls `dsb_add_storybook`. Pass
`NO_TESTS` to register neither. Run them with the rest of the suite, or alone:

```sh
ctest --preset dev-headless
ctest --preset dev-headless -L snapshot
```

## In CI

The repository has no CI workflow yet; the commands below are what a CI job runs. Use the
headless preset: it needs no display and no SDL3.

```sh
cmake --preset dev-headless
cmake --build --preset dev-headless --target demo_storybook
build/dev-headless/examples/demo/storybook/demo_storybook test \
    --junit dsb-out/junit.xml --html dsb-out/report --out dsb-out
```

- The exit code fails the job: 1 for test failures, 3 for a run that could not start.
- Publish `dsb-out/junit.xml` to the CI's test report view, and keep `dsb-out/` (the HTML report
  and the evidence images) as a build artifact, so that failures can be reviewed as images.
- Never run `--update-baselines` in CI. Baselines are reviewed and committed by people.
- The committed baselines were written on Linux x86-64 with GCC. Other platforms and compilers are
  designed to produce the same pixels, but that is not verified yet; see
  [Determinism](determinism.md).

A GitHub Actions job could look like this (an example to adapt, not a file in the repository):

```yaml
jobs:
  storybook:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - run: sudo apt-get install -y ninja-build
      - run: cmake --preset dev-headless
      - run: cmake --build --preset dev-headless --target demo_storybook
      - run: >
          build/dev-headless/examples/demo/storybook/demo_storybook test
          --junit dsb-out/junit.xml --html dsb-out/report --out dsb-out
      - if: always()
        uses: actions/upload-artifact@v4
        with:
          name: storybook-report
          path: dsb-out/
```
