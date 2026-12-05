# Review a component

Report what you find; do not change any files.

1. Read `dsb://conventions`, the component's docs at `dsb://components/<id>` and the schema of its args at `dsb://schema/<id>`.
2. For each of its stories (list_stories with the filter `<Category>/<Name>/*`), call get_story, then render_matrix with themes ["dark", "light"] and scales ["100", "125", "150", "200"].
3. Probe the edges with render: empty and very long text, every enum value, both ends of every range, and the states hover, pressed, focus and disabled.
4. run_tests with the filter `<Category>/<Name>/*`.

Report what you found, most severe first, each with the story, mode and args that show it and the fix you suggest:

- contract violations: props without defaults, callbacks, global state, members without docs;
- visual defects: clipping, overlap, poor contrast or misalignment, in any theme or at any scale;
- missing coverage: edge cases or states no story shows, a missing Default story, an interactive state without a story of its own;
- failing tests.
