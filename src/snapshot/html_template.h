#pragma once

#include <string_view>

namespace dsb::snapshot {

/// The report's style sheet: the workbench's design tokens (dark, and light through
/// prefers-color-scheme), so the report looks like the GUI it comes from.
inline constexpr std::string_view kReportStyle = R"css(
:root {
  color-scheme: dark light;
  --bg-app: #111111; --bg-panel: #171717; --bg-sunken: #0C0C0C; --bg-hover: #252525;
  --border-subtle: #262626; --border-strong: #3A3A3A;
  --text-primary: #EDEDED; --text-secondary: #A8A8A8; --text-muted: #7A7A7A;
  --accent: #EDEDED;
  --success: #5DB37E; --warning: #D7A54A; --danger: #E06C75; --info: #8FA7BA;
  --checker-a: #1C1C1C; --checker-b: #242424;
  --selected: #2E2E2E;
}
@media (prefers-color-scheme: light) {
  :root {
    --bg-app: #F5F5F5; --bg-panel: #FFFFFF; --bg-sunken: #EDEDED; --bg-hover: #EBEBEB;
    --border-subtle: #E5E5E5; --border-strong: #CCCCCC;
    --text-primary: #171717; --text-secondary: #525252; --text-muted: #737373;
    --accent: #1C1C1C;
    --success: #2E8555; --warning: #9A6512; --danger: #C23B47; --info: #3F6A88;
    --checker-a: #FFFFFF; --checker-b: #EFEFEF;
    --selected: #E2E2E2;
  }
}
* { box-sizing: border-box; }
body {
  margin: 0; background: var(--bg-app); color: var(--text-primary);
  font: 14px/1.5 Inter, ui-sans-serif, system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
}
code, pre {
  font-family: "JetBrains Mono", ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
  font-size: 13px;
}
.page { max-width: 1200px; margin: 0 auto; padding: 24px; }
.top { display: flex; flex-wrap: wrap; align-items: baseline; gap: 4px 16px; margin-bottom: 12px; }
h1 { margin: 0; font-size: 24px; font-weight: 600; }
.verdict { margin: 0; font-size: 16px; font-weight: 600; }
.verdict.ok { color: var(--success); }
.verdict.problems { color: var(--danger); }
.meta { width: 100%; margin: 0; color: var(--text-muted); }
.totals {
  display: flex; flex-wrap: wrap; gap: 8px; margin: 0 0 16px; padding: 0; list-style: none;
}
.badge {
  display: inline-flex; align-items: center; gap: 6px; padding: 2px 10px; border-radius: 999px;
  font-size: 12px; font-weight: 600; white-space: nowrap;
  color: var(--tone); background: color-mix(in srgb, var(--tone) 16%, transparent);
}
.badge::before {
  content: ""; width: 6px; height: 6px; border-radius: 50%; background: currentColor;
}
.badge.zero { opacity: 0.45; }
.passed { --tone: var(--success); }
.failed, .error { --tone: var(--danger); }
.missing-baseline { --tone: var(--warning); }
.updated { --tone: var(--info); }
.skipped { --tone: var(--text-muted); }
.toolbar {
  position: sticky; top: 0; z-index: 1; display: flex; flex-wrap: wrap; align-items: center;
  gap: 8px 16px; margin: 0 0 16px; padding: 8px 0;
  background: var(--bg-app); border-bottom: 1px solid var(--border-subtle);
}
.toolbar .label { color: var(--text-muted); font-size: 12px; }
.segmented {
  display: inline-flex; gap: 2px; padding: 2px; border-radius: 6px;
  background: var(--bg-sunken); border: 1px solid var(--border-subtle);
}
.segmented button {
  padding: 3px 10px; border: 0; border-radius: 4px; cursor: pointer;
  font: inherit; font-size: 13px; color: var(--text-secondary); background: transparent;
}
.segmented button:hover { color: var(--text-primary); background: var(--bg-hover); }
.segmented button[aria-pressed="true"] { color: var(--text-primary); background: var(--selected); }
button:focus-visible { outline: 2px solid var(--accent); outline-offset: 1px; }
.no-js .toolbar, .no-js .views { display: none; }
.story {
  margin-bottom: 12px; overflow: hidden; border-radius: 6px;
  background: var(--bg-panel); border: 1px solid var(--border-subtle);
}
.story > h2 {
  display: flex; flex-wrap: wrap; align-items: baseline; gap: 4px 12px; margin: 0;
  padding: 10px 16px; font-size: 14px; font-weight: 600;
}
.story > h2 code { color: var(--text-muted); font-weight: 400; }
.case { padding: 10px 16px; border-top: 1px solid var(--border-subtle); }
.case-head { display: flex; flex-wrap: wrap; align-items: baseline; gap: 4px 12px; }
.kind { min-width: 64px; color: var(--text-secondary); }
.mode { color: var(--text-secondary); }
.message { flex: 1 1 320px; overflow-wrap: anywhere; }
.time, .metrics { color: var(--text-muted); font-size: 12px; font-variant-numeric: tabular-nums; }
.metrics { margin: 2px 0 0; }
details { margin-top: 6px; }
summary { color: var(--text-secondary); cursor: pointer; }
pre {
  margin: 6px 0 0; padding: 8px 12px; white-space: pre-wrap; overflow-wrap: anywhere;
  border-radius: 4px; background: var(--bg-sunken); border: 1px solid var(--border-subtle);
}
.log-warn { color: var(--warning); }
.log-error { color: var(--danger); }
.evidence { margin-top: 10px; }
.views { margin-bottom: 8px; }
.figures { display: flex; flex-wrap: wrap; align-items: flex-start; gap: 16px; }
figure { display: none; margin: 0; max-width: 100%; }
.evidence[data-view="side"] figure,
.evidence[data-view="baseline"] figure[data-role="baseline"],
.evidence[data-view="actual"] figure[data-role="actual"],
.evidence[data-view="diff"] figure[data-role="diff"] { display: block; }
figcaption { margin-top: 4px; color: var(--text-muted); font-size: 12px; }
.frame {
  display: inline-block; max-width: 100%; overflow: auto; line-height: 0;
  border: 1px solid var(--border-strong); border-radius: 4px;
  background: repeating-conic-gradient(var(--checker-a) 0 25%, var(--checker-b) 0 50%)
    0 0 / 16px 16px;
}
.frame img { display: block; image-rendering: pixelated; }
.unavailable {
  padding: 16px; color: var(--text-muted); font-size: 12px;
  border: 1px dashed var(--border-strong); border-radius: 4px;
}
.empty {
  padding: 32px; text-align: center; color: var(--text-muted);
  background: var(--bg-panel); border: 1px dashed var(--border-strong); border-radius: 6px;
}
body[data-filter="problems"] .story:not(.problem),
body[data-filter="problems"] .case:not(.problem) { display: none; }
)css";

/// The report's script: the problems / all filter, the image zoom, and each case's baseline /
/// actual / diff / side-by-side toggle. Without it the page shows everything, side by side.
inline constexpr std::string_view kReportScript = R"js(
(() => {
  const body = document.body;
  body.classList.remove("no-js");
  const press = (group, pressed) => {
    for (const button of group.querySelectorAll("button")) {
      button.setAttribute("aria-pressed", String(button === pressed));
    }
  };
  const onPress = (group, handle) => {
    group.addEventListener("click", (event) => {
      const button = event.target.closest("button");
      if (button) {
        press(group, button);
        handle(button);
      }
    });
  };
  const filters = document.getElementById("filters");
  onPress(filters, (button) => { body.dataset.filter = button.dataset.filter; });
  const initial = Number(body.dataset.problems) > 0 ? "problems" : "all";
  filters.querySelector(`[data-filter="${initial}"]`).click();
  const zoom = (factor) => {
    for (const image of document.querySelectorAll(".frame img")) {
      const apply = () => {
        if (image.naturalWidth > 0) {
          image.style.width = `${image.naturalWidth * factor}px`;
        }
      };
      if (image.complete) {
        apply();
      } else {
        image.addEventListener("load", apply, { once: true });
      }
    }
  };
  onPress(document.getElementById("zoom"), (button) => zoom(Number(button.dataset.zoom)));
  zoom(1);
  for (const evidence of document.querySelectorAll(".evidence")) {
    const views = evidence.querySelector(".views");
    if (views) {
      onPress(views, (button) => { evidence.dataset.view = button.dataset.view; });
    }
  }
})();
)js";

}  // namespace dsb::snapshot
