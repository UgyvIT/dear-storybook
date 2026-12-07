# Table

`Data/Table` · id `data-table` · props `sample::TableProps` · drawn by `Table(id, props)`

## Props

| Prop | Type | Default | Constraints | Description |
| --- | --- | --- | --- | --- |
| `columns` | `std::span<const Column>` | `[{"title":"Order","width":120.0,"sortable":true…` |  | Column definitions. |
| `columns[].title` | `std::string_view` | `"Column"` |  |  |
| `columns[].width` | `float` | `0.0` | range 0–600 px |  |
| `columns[].sortable` | `bool` | `true` |  |  |
| `tags` | `std::span<const std::string_view>` | `["urgent","export"]` |  |  |
| `weights` | `std::vector<float>` | `[0.25,0.75]` | range 0–1 |  |
| `rows` | `std::vector<std::string>` | `["A-1","B-2"]` |  |  |
| `highlight` | `std::optional<float>` | `null` | range 0–100 % |  |
| `footer` | `std::optional<CardFooter>` | `{…}` |  |  |
| `footer.primaryLabel` | `std::string_view` | `"Save"` |  | Main action. |
| `footer.secondaryLabel` | `std::string_view` | `"Cancel"` |  |  |

## Stories

### Default

`data-table--default`

```cpp
Table("##id", {});
```
