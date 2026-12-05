# Describe how the images changed

1. Call run_tests with `{"kinds": ["snapshot"]}`, and a filter when the change is confined to some components.
2. For each failed case, call diff with its story and mode and study the image: the baseline on the left, the current image in the middle, the differing pixels highlighted on the right.
3. Write a change description a reviewer can follow without the images: for each changed story and mode, what moved, resized, changed colour, appeared or disappeared, where, and how many pixels differ. Group the cases that share one cause.
4. Say which changes look intended and which look like regressions, and why.

Cases with a missing baseline are new stories, not changes: list them separately. Do not try to change the baselines; the user accepts intended changes with `dearstorybook test --update-baselines`.
