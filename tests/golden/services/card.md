# Card

`Layout/Card` · id `layout-card` · props `sample::CardProps` · drawn by `Card(id, props)`

A framed group.

## Props

| Prop | Type | Default | Constraints | Description |
| --- | --- | --- | --- | --- |
| `title` | `std::string_view` | `"Order 1042"` |  |  |
| `accent` | `Color` | `[0.42,0.55,1.0,1.0]` |  | Highlight colour. |
| `padding` | `Size2` | `[12.0,8.0]` | range 0–32 px |  |
| `footer` | `CardFooter` |  |  | Action buttons. |
| `footer.primaryLabel` | `std::string_view` | `"Save"` |  | Main action. |
| `footer.secondaryLabel` | `std::string_view` | `"Cancel"` |  |  |

## Stories

### Default

`layout-card--default`

```cpp
Card("##id", {});
```
