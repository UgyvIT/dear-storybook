# Status badge

`Display/Status badge` · id `display-status-badge` · props `sample::BadgeProps` · drawn by `StatusBadge(id, props)`

Shows the state of an order.

## Props

| Prop | Type | Default | Constraints | Description |
| --- | --- | --- | --- | --- |
| `text` | `std::string_view` | `"Received"` |  | The label; always text, never colour alone. |
| `tone` | `Tone` | `"Info"` | one of: Neutral, Info, Success, Warning, Danger | Semantic colour. |
| `filled` | `bool` | `true` |  |  |
| `maxWidth` | `float` | `0.0` | range 0–400 px | 0 = no limit. |
| `count` | `int` | `3` | range 0–99 |  |
| `limit` | `unsigned int` | `10` | min 0 |  |
| `ratio` | `double` | `0.5` | range 0–1 · step 0.05 |  |
| `note` | `std::string` | `"owned"` | multiline |  |
| `tooltip` | `const char*` | `"Status of the order"` | suggestions: Status of the order, Waiting |  |

## Stories

### Default

`display-status-badge--default`

```cpp
StatusBadge("##id", {});
```

### Warning

`display-status-badge--warning`

```cpp
StatusBadge("##id", {.text = "Waiting for truck", .tone = Tone::Warning});
```

### Long text

`display-status-badge--long-text` · test modes: `dark`, `light,compact` · budget: at most 2000 vertices · snapshot threshold 0.2 · play script · own render function

Wraps at maxWidth.

```cpp
StatusBadge("##id", {
    .text = "Waiting for the truck from the northern warehouse",
    .maxWidth = 120.0f,
});
```
