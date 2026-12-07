// Opens a web storybook in emulated phones and checks that the workbench runs there and answers
// a finger. Run by tools/check-web-mobile.sh inside the Playwright image; not a CTest test.
//
//   node mobile_check.mjs <web directory> <output directory> <playwright-core index.mjs>
//
// Serves the web directory itself, opens its first page on each phone, waits for the
// workbench, and writes <phone>.png and <phone>.json (the page's Module.dsbState()) into the
// output directory. Prints what did not hold and exits with 1 when anything failed.

import { createServer } from "node:http";
import { readdir, readFile, writeFile } from "node:fs/promises";
import { extname, join, normalize } from "node:path";

const [webDirectory, outputDirectory, playwrightCore] = process.argv.slice(2);
const { chromium, devices } = await import(playwrightCore);

// The phones to emulate, as Playwright describes them.
const kPhones = [
  { name: "Pixel 7", file: "pixel-7", browser: chromium },
];
// Long enough for the software renderer of a container to start the workbench.
const kStartTimeoutMs = 90_000;
// Frames drawn before the workbench counts as running: past start-up and the first layout.
const kRunningFrames = 10;

const kTypes = {
  ".html": "text/html; charset=utf-8",
  ".js": "text/javascript",
  ".wasm": "application/wasm",
  ".json": "application/json",
  ".png": "image/png",
  ".svg": "image/svg+xml",
};

// A static file server for the web directory, on a free loopback port.
function serve(directory) {
  const server = createServer(async (request, response) => {
    try {
      // Decoded in here: a malformed escape (%E0) throws, and an error out of the handler would
      // end the whole check.
      const path = normalize(decodeURIComponent(new URL(request.url, "http://page").pathname));
      const body = await readFile(join(directory, path.replace(/^(\.\.[/\\])+/, "")));
      response.writeHead(200, { "Content-Type": kTypes[extname(path)] ?? "application/octet-stream" });
      response.end(body);
    } catch {
      response.writeHead(404).end();
    }
  });
  return new Promise((resolve) => server.listen(0, "127.0.0.1", () => resolve(server)));
}

// What the page shows once the workbench runs or has given up: the problem screen's text (or
// null), the workbench's state, and the canvas' sizes.
async function look(page) {
  await page.waitForFunction(
      (frames) => document.querySelector(".screen[role=alert]") !== null ||
                  (window.Module?.dsbState?.().frames ?? 0) >= frames,
      kRunningFrames, { timeout: kStartTimeoutMs });
  return page.evaluate(() => {
    const canvas = document.getElementById("canvas");
    return {
      problem: document.querySelector(".screen[role=alert]")?.innerText ?? null,
      state: Module.dsbState(),
      canvas: { width: canvas.width, height: canvas.height, cssWidth: canvas.clientWidth,
                cssHeight: canvas.clientHeight, ratio: window.devicePixelRatio },
    };
  });
}

// How long a step waits for the workbench to show its effect.
const kStepTimeoutMs = 10_000;

// Waits until the workbench's state satisfies `holds`; returns it, or null on timeout.
async function stateWhen(page, holds) {
  const deadline = Date.now() + kStepTimeoutMs;
  for (;;) {
    const state = await page.evaluate(() => Module.dsbState());
    if (holds(state)) {
      return state;
    }
    if (Date.now() > deadline) {
      return null;
    }
    await page.waitForTimeout(100);
  }
}

// A finger from `from` to `to` (CSS px), one move per display frame, through the browser's own
// touch events (Chromium's DevTools protocol).
async function swipe(page, from, to, steps = 20) {
  const cdp = await page.context().newCDPSession(page);
  const touch = (type, point) => cdp.send("Input.dispatchTouchEvent", {
    type, touchPoints: point ? [{ x: point.x, y: point.y, id: 1 }] : [] });
  await touch("touchStart", from);
  for (let step = 1; step <= steps; ++step) {
    await page.waitForTimeout(16);
    await touch("touchMove", { x: from.x + (to.x - from.x) * step / steps,
                               y: from.y + (to.y - from.y) * step / steps });
  }
  await touch("touchEnd", null);
  await cdp.detach();
}

// The centre of the compact layout's bottom bar item `index` (Stories, Canvas, Controls, Docs,
// More): 56 CSS px tall across the bottom, five equal items.
function barItem(viewport, index) {
  return { x: Math.round((index + 0.5) * viewport.width / 5), y: viewport.height - 28 };
}

// Taps the bottom bar item `index` and waits for its view.
async function showView(page, index, view) {
  const at = barItem(page.viewportSize(), index);
  await page.touchscreen.tap(at.x, at.y);
  if ((await stateWhen(page, (s) => s.activeView === view)) !== null) {
    return null;
  }
  const state = await page.evaluate(() => Module.dsbState());
  return `tapping the bottom bar did not show ${view}: ${JSON.stringify(state)}`;
}

// Two fingers around `centre` move apart from `from` to `to` pixels.
async function pinch(page, centre, from, to, steps = 10) {
  const cdp = await page.context().newCDPSession(page);
  const points = (spread) => [{ x: centre.x - spread / 2, y: centre.y, id: 1 },
                              { x: centre.x + spread / 2, y: centre.y, id: 2 }];
  await cdp.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: points(from) });
  for (let step = 1; step <= steps; ++step) {
    await page.waitForTimeout(16);
    await cdp.send("Input.dispatchTouchEvent",
                   { type: "touchMove", touchPoints: points(from + (to - from) * step / steps) });
  }
  await cdp.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
  await cdp.detach();
}

// A finger that rests on `at` for `ms` before it lifts, as a person's tap does; Playwright's own
// tap lifts at once, before the workbench has drawn a frame.
async function hold(page, at, ms) {
  const cdp = await page.context().newCDPSession(page);
  await cdp.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ ...at, id: 1 }] });
  await page.waitForTimeout(ms);
  await cdp.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
  await cdp.detach();
}

// The middle of the story list's search box, under the 48 CSS px top bar.
const kSearchBox = { x: 200, y: 82 };

// The middle of the More sheet's first row (Code): three 48 px rows above its 8 px padding.
function codeRow(viewport) {
  return { x: 60, y: Math.round(viewport.height - 8 - 2.5 * 48) };
}

// What a finger must be able to do, in order; each step returns null or what went wrong.
const kSteps = [
  (page) => showView(page, 0, "sidebar"),
  async (page) => {
    // Up the story list: it scrolls, and no story opens on the way.
    const before = (await page.evaluate(() => Module.dsbState())).story;
    const height = page.viewportSize().height;
    await swipe(page, { x: 150, y: Math.round(height * 0.7) }, { x: 150, y: Math.round(height * 0.3) });
    if ((await stateWhen(page, (s) => (s.scroll?.y ?? 0) > 0)) === null) {
      return "a swipe up the story list did not scroll it";
    }
    // A tap while the list still glides only stops it, as on any phone: wait until it rests.
    const state = await stateWhen(page, (s) => s.scroll?.settled === true);
    if (state === null) {
      return "the story list did not stop gliding";
    }
    return state.story === before ? null : `the swipe opened ${state.story}`;
  },
  (page) => showView(page, 2, "controls"),
  (page) => showView(page, 1, "canvas"),
  async (page) => {
    // Two fingers spread on the canvas: the story grows.
    const { width, height } = page.viewportSize();
    await pinch(page, { x: Math.round(width / 2), y: Math.round(height / 2) }, 80, 200);
    const state = await stateWhen(page, (s) => s.canvas?.fit === false && s.canvas.zoom > 1.5);
    return state === null ? "pinching the canvas did not zoom in" : null;
  },
  async (page) => {
    // Copy in the Code view puts the snippet on the system's clipboard, not only the program's.
    const viewport = page.viewportSize();
    await page.evaluate(() => navigator.clipboard.writeText(""));
    await hold(page, barItem(viewport, 4), 120);
    await page.waitForTimeout(500);  // the More sheet rises
    await hold(page, codeRow(viewport), 120);
    if ((await stateWhen(page, (s) => s.activeView === "code")) === null) {
      return "the More sheet did not show Code";
    }
    await hold(page, { x: viewport.width - 44, y: 82 }, 120);  // the snippet's Copy
    const deadline = Date.now() + kStepTimeoutMs;
    let text = "";
    while (text === "" && Date.now() < deadline) {
      await page.waitForTimeout(100);
      text = await page.evaluate(() => navigator.clipboard.readText());
    }
    return text !== "" ? null : "Copy in the Code view put nothing on the clipboard";
  },
  (page) => showView(page, 0, "sidebar"),
  async (page) => {
    // A tap on the search box opens the phone's keyboard, and what it types arrives: as text
    // without key events (predictive text) and as keys.
    await hold(page, kSearchBox, 120);
    const opened = await page.waitForFunction(() => document.activeElement?.id === "keyboard",
                                              null, { timeout: kStepTimeoutMs })
                       .then(() => true, () => false);
    if (!opened) {
      return "a tap on the search box did not open the keyboard";
    }
    await page.keyboard.insertText("war");
    await page.keyboard.type("n");
    const state = await stateWhen(page, (s) => s.search === "warn");
    return state === null
        ? `typing on the keyboard did not reach the search box: ${
              JSON.stringify((await page.evaluate(() => Module.dsbState())).search)}`
        : null;
  },
  async (page) => {
    // A keyboard that composes a word shows it while it composes, and its correction replaces
    // it when committed.
    const cdp = await page.context().newCDPSession(page);
    await cdp.send("Input.imeSetComposition", { text: "ig", selectionStart: 2, selectionEnd: 2 });
    const composing = await stateWhen(page, (s) => s.search === "warnig");
    await cdp.send("Input.insertText", { text: "ing" });
    const committed = await stateWhen(page, (s) => s.search === "warning");
    await cdp.detach();
    const search = (await page.evaluate(() => Module.dsbState())).search;
    if (composing === null) {
      return `a word being composed did not show in the search box: ${JSON.stringify(search)}`;
    }
    return committed === null
        ? `the committed word did not replace the composed one: ${JSON.stringify(search)}`
        : null;
  },
  async (page) => {
    // A tap moves the caret: a composition in progress stays as typed, and what the keyboard
    // sends after the tap starts afresh instead of correcting it.
    const cdp = await page.context().newCDPSession(page);
    await cdp.send("Input.imeSetComposition", { text: "xy", selectionStart: 2, selectionEnd: 2 });
    const composing = await stateWhen(page, (s) => s.search === "warningxy");
    await hold(page, kSearchBox, 120);  // past the text: the caret goes to its end
    await cdp.send("Input.insertText", { text: "xz" });
    const kept = await stateWhen(page, (s) => s.search === "warningxyxz");
    await cdp.detach();
    const search = (await page.evaluate(() => Module.dsbState())).search;
    if (composing === null) {
      return `a word being composed did not show in the search box: ${JSON.stringify(search)}`;
    }
    return kept === null
        ? `a tap did not end the composition where it was typed: ${JSON.stringify(search)}`
        : null;
  },
];

// What must hold on every phone once the workbench runs; each returns null or what went wrong.
const kChecks = [
  ({ problem }) => problem === null ? null : `the page shows a problem: ${problem}`,
  ({ state }) => state.frames >= kRunningFrames ? null : "the workbench draws no frames",
  ({ state }) => state.story ? null : "the workbench opened no story",
  ({ state }) => state.layout === "compact" ? null : `the layout is ${state.layout}, not compact`,
  ({ state }) => state.activeView === "canvas" ? null : `it opens on ${state.activeView}`,
  ({ canvas }, viewport) =>
      canvas.cssWidth === viewport.width && canvas.cssHeight === viewport.height
          ? null
          : `the canvas is ${canvas.cssWidth} x ${canvas.cssHeight} CSS px on a ` +
                `${viewport.width} x ${viewport.height} screen`,
  ({ canvas }) =>
      Math.abs(canvas.width - canvas.cssWidth * canvas.ratio) <= 1 &&
              Math.abs(canvas.height - canvas.cssHeight * canvas.ratio) <= 1
          ? null
          : `the canvas has ${canvas.width} x ${canvas.height} pixels, not its CSS size ` +
                `times the pixel ratio ${canvas.ratio}`,
];

async function checkPhone(phone, url) {
  // SwiftShader: a container has no GPU, and WebGL 2 must still work.
  const browser = await phone.browser.launch({
    args: ["--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist"],
  });
  const failures = [];
  try {
    // The clipboard as a page served from localhost may use it, for the Copy step.
    const context = await browser.newContext({
      ...devices[phone.name], permissions: ["clipboard-read", "clipboard-write"] });
    const page = await context.newPage();
    page.on("pageerror", (error) => failures.push(`uncaught: ${error.message}`));
    await page.goto(url);
    const seen = await look(page);
    await page.screenshot({ path: join(outputDirectory, `${phone.file}.png`) });
    await writeFile(join(outputDirectory, `${phone.file}.json`),
                    `${JSON.stringify(seen, null, 2)}\n`);
    for (const check of kChecks) {
      const failure = check(seen, page.viewportSize());
      if (failure !== null) {
        failures.push(failure);
      }
    }
    if (failures.length === 0) {
      // Each step starts where the one before left off: after a failure, the rest would only
      // fail for it, and bury it.
      for (const step of kSteps) {
        const failure = await step(page);
        if (failure !== null) {
          failures.push(failure);
          break;
        }
      }
      await page.screenshot({ path: join(outputDirectory, `${phone.file}-after-steps.png`) });
    }
  } catch (error) {
    failures.push(error.message.split("\n")[0]);
  } finally {
    await browser.close();
  }
  return failures;
}

const pages = (await readdir(webDirectory)).filter((name) => name.endsWith(".html")).sort();
if (pages.length === 0) {
  console.log(`check-web-mobile: no .html page in ${webDirectory}`);
  process.exit(1);
}
const server = await serve(webDirectory);
const url = `http://127.0.0.1:${server.address().port}/${pages[0]}`;
let failed = false;
for (const phone of kPhones) {
  const failures = await checkPhone(phone, url);
  failed ||= failures.length > 0;
  console.log(`check-web-mobile: ${phone.name}: ${failures.length === 0 ? "ok" : "FAILED"}`);
  for (const failure of failures) {
    console.log(`check-web-mobile:   ${failure}`);
  }
}
server.close();
process.exitCode = failed ? 1 : 0;
