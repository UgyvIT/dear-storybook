# Write a new component

1. Read `dsb://conventions` and follow it exactly. Find the components of the same category with list_components and read the docs of one or two at `dsb://components/<id>`, to match their style.
2. Write `<Name>Props`, `<Name>Result`, the `<Name>` function and its `Describe`, then `<Name>.stories.cpp` with a `Default` story first and stories for the real use cases and the edges: empty and very long text, every enum value, both ends of every range, and every state.
3. Rebuild the storybook and restart this server, which is the storybook's own program; then check with list_stories that the new stories are there.
4. Look at it: render_matrix with themes ["dark", "light"] and scales ["100", "125", "150", "200"]. Fix what looks wrong and look again.
5. run_tests with the filter `<id>--*`, `<id>` being the new component's id: every smoke test must pass.
6. New stories have no baselines yet, so their snapshot tests report missing baselines; that is expected. The user records them with `dearstorybook test --update-baselines` after reviewing the images.

Finish with a short summary: the files you wrote, the stories, and anything you were unsure about.
