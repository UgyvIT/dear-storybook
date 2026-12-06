// Opens a web storybook in emulated phones and checks that the workbench runs there. Run by
// tools/check-web-mobile.sh inside the Playwright image; not a CTest test.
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
    const path = normalize(decodeURIComponent(new URL(request.url, "http://page").pathname));
    try {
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

// What must hold on every phone; each entry returns null or what went wrong.
const kChecks = [
  ({ problem }) => problem === null ? null : `the page shows a problem: ${problem}`,
  ({ state }) => state.frames >= kRunningFrames ? null : "the workbench draws no frames",
  ({ state }) => state.story ? null : "the workbench opened no story",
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
    const context = await browser.newContext({ ...devices[phone.name] });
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
  } catch (error) {
    failures.push(error.message.split("\n")[0]);
  } finally {
    await browser.close();
  }
  return failures;
}

const pages = (await readdir(webDirectory)).filter((name) => name.endsWith(".html")).sort();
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
