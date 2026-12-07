---
name: "dearstorybook"
description: "Work on the dearstorybook storybook's C++ Dear ImGui components: find and render stories, test them against their baselines, and write or review components with this server's tools."
---

# The dearstorybook storybook

dearstorybook is a storybook of C++ Dear ImGui components. Each component has stories: named starting states with args. A deterministic software renderer draws them, so the same story, args and mode always give the same image, and the snapshot tests compare each image with a baseline PNG. A changed image is a changed component or changed args, never noise.

## Tools, in working order

- **list_components** and **list_stories** show what exists. Story ids such as `display-status-badge--default` are what the other tools take; filters are globs on ids and title paths, such as `Display/*`.
- **get_story** gives a story's args schema, initial args, C++ snippet and test modes. Read it before changing args.
- **render** draws one story, with its metrics, logs and actions. Change args, mode, viewport, forced states or background to see a variant.
- **render_matrix** draws a story in many modes on one contact sheet: the quickest check of a change across themes, densities and scales.
- **run_tests** runs the smoke tests (the story draws without errors or warnings) and the snapshot tests (the image matches its baseline). Give it a filter: the whole storybook takes long.
- **diff** shows one story's baseline, current image and differing pixels side by side.
- **get_logs** shows what the server logged, when a tool misbehaves.

## Resources

- `dsb://conventions`: the contract every component follows and the project's own rules. Read it before writing or reviewing a component.
- `dsb://components/<id>`: a component's docs, with its props table, usage and stories.
- `dsb://schema/<id>`: the JSON Schema of a component's or a story's args.
- `dsb://stories/<id>/image.png`: a story drawn in the default mode; render draws it in other modes and with other args.

## Rules

- Look before you claim: render after every change, and check the modes with render_matrix.
- Modes are strings such as `light,compact,150`; [the modes reference](reference/modes.md) lists this storybook's values.
- Do not try to change the baselines; the user accepts intended changes with `dearstorybook test --update-baselines`.

## Tasks

- [Write a new component](workflows/new-component.md)
- [Review a component](workflows/review-component.md)
- [Describe how the images changed](workflows/visual-change.md)
