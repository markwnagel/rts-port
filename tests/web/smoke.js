/*
 * smoke.js - headless browser test of the web build and its loader page.
 *
 *   node tests/web/smoke.js <build-web/code>
 *
 * Serves the build with stand-in data files (empty MIX archives, not game
 * data) and checks, in Chromium via Playwright, that:
 *   1. the page downloads the files, starts the engine, and the engine stops
 *      with its "data files were not found" message (the stand-ins hold none);
 *   2. after a reload the files come from browser storage (no download);
 *   3. a missing required file gives a clear error and no start.
 */
"use strict";
const http = require("http");
const fs = require("fs");
const path = require("path");
const { chromium } = require("playwright");

const dir = path.resolve(process.argv[2] || "build-web/code");
const types = { ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm" };
const EMPTY_MIX = Buffer.alloc(10);	// flags 0, no files, body size 0
let dataFiles = { "REDALERT.MIX": EMPTY_MIX, "MAIN.MIX": EMPTY_MIX };
let dataRequests = [];

const server = http.createServer((req, res) => {
	const url = decodeURIComponent(req.url.split("?")[0]);
	if (url.startsWith("/data/")) {
		const name = url.slice(6);
		dataRequests.push(name);
		if (dataFiles[name]) { res.writeHead(200, { "Content-Length": dataFiles[name].length }); res.end(dataFiles[name]); }
		else { res.writeHead(404); res.end(); }
		return;
	}
	if (url === "/config.js") {
		res.writeHead(200, { "Content-Type": "text/javascript" });
		res.end('window.GAME_CONFIG = { dataUrl: "data/", required: ["REDALERT.MIX", "MAIN.MIX"], optional: ["EXPAND.MIX"] };');
		return;
	}
	const file = path.join(dir, url === "/" ? "index.html" : url);
	if (!file.startsWith(dir) || !fs.existsSync(file)) { res.writeHead(404); res.end(); return; }
	res.writeHead(200, { "Content-Type": types[path.extname(file)] || "application/octet-stream" });
	fs.createReadStream(file).pipe(res);
});

let failures = 0;
function check(ok, what) {
	console.log((ok ? "ok   " : "FAIL ") + what);
	if (!ok) failures++;
}

async function runPage(page, base) {
	await page.goto(base + "/index.html");
	await page.click("#start");
	await page.waitForFunction(() => {
		const s = document.getElementById("status").textContent;
		return /exited|Could not start|error/i.test(s);
	}, null, { timeout: 120000 });
	return page.textContent("#status");
}

(async () => {
	await new Promise(r => server.listen(0, "127.0.0.1", r));
	const base = "http://127.0.0.1:" + server.address().port;
	const browser = await chromium.launch();
	try {
		const context = await browser.newContext();
		let page = await context.newPage();
		const errors = [];
		page.on("pageerror", e => errors.push(e.message));
		page.on("dialog", d => d.dismiss());

		let text = await runPage(page, base);
		check(/data files were not found/.test(text), "engine starts and reports the missing game data");
		check(dataRequests.includes("REDALERT.MIX") && dataRequests.includes("MAIN.MIX"), "required files downloaded");
		check(dataRequests.includes("EXPAND.MIX"), "optional file tried");
		check(errors.length === 0, "no page errors" + (errors.length ? ": " + errors.join("; ") : ""));

		dataRequests = [];
		await page.close();
		page = await context.newPage();
		page.on("dialog", d => d.dismiss());
		text = await runPage(page, base);
		check(/data files were not found/.test(text), "second start runs the engine again");
		check(dataRequests.length === 0, "second start uses browser storage (requests: " + dataRequests.join(", ") + ")");
		await context.close();

		dataFiles = { "REDALERT.MIX": EMPTY_MIX };
		const fresh = await browser.newContext();
		page = await fresh.newPage();
		text = await runPage(page, base);
		check(/Could not start: MAIN\.MIX: the server answered 404/.test(text), "missing required file is reported");
		await fresh.close();
	} finally {
		await browser.close();
		server.close();
	}
	console.log(failures ? failures + " check(s) failed" : "all checks passed");
	process.exit(failures ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
