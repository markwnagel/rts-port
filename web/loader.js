/*
 * loader.js - starts the web build (game.js / game.wasm) with the player's
 * own game data.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * The game's .MIX files are fetched once from GAME_CONFIG.dataUrl (a private
 * location the player controls, see config.example.js) and kept in this
 * browser's IndexedDB, mounted at /game with Emscripten's IDBFS. Saved games
 * and REDALERT.INI live there too and are written back periodically and when
 * the page is hidden. Nothing is sent anywhere else.
 */
(function () {
	"use strict";

	var MOUNT = "/game";
	var config = window.GAME_CONFIG || {};
	var dataUrl = config.dataUrl || "data/";
	var required = config.required || ["REDALERT.MIX", "MAIN.MIX"];
	var optional = config.optional || [];
	var credentials = config.credentials || "include";

	var panel = document.getElementById("panel");
	var statusEl = document.getElementById("status");
	var progressEl = document.getElementById("progress");
	var startBtn = document.getElementById("start");
	var forgetBtn = document.getElementById("forget");
	var canvas = document.getElementById("canvas");

	var running = false;
	var lastMessage = "";
	var syncing = false, syncAgain = false;

	function status(text, isError) {
		statusEl.textContent = text;
		statusEl.className = isError ? "error" : "";
	}

	function progress(done, total) {
		if (total == null) { progressEl.hidden = true; return; }
		progressEl.hidden = false;
		progressEl.max = total || 1;
		progressEl.value = done;
	}

	function mb(bytes) { return (bytes / 1048576).toFixed(1) + " MB"; }

	/* ---------------------------------------------------------------- *
	 * The Emscripten module. game.js reads window.Module when it loads.
	 */
	var runtimeReady = new Promise(function (resolve) {
		window.Module = {
			canvas: canvas,
			noInitialRun: true,
			print: function (t) { console.log(t); },
			printErr: function (t) { console.warn(t); },
			onRuntimeInitialized: resolve,
			onMessageBox: function (title, text) {
				lastMessage = (title ? title + ": " : "") + text;
				status(lastMessage, true);
				panel.hidden = false;
			},
			onExit: function (code) { finished("The game has exited" + (code ? " (code " + code + ")." : ".")); },
			onAbort: function (what) { finished("The game stopped with an error: " + what, true); },
			setStatus: function () {},
			locateFile: function (path) { return path; }
		};
	});

	function loadScript(src) {
		return new Promise(function (resolve, reject) {
			var s = document.createElement("script");
			s.src = src;
			s.onload = resolve;
			s.onerror = function () { reject(new Error("could not load " + src)); };
			document.body.appendChild(s);
		});
	}

	function syncfs(populate) {
		return new Promise(function (resolve, reject) {
			Module.FS.syncfs(populate, function (err) { err ? reject(err) : resolve(); });
		});
	}

	/* Write MEMFS changes (saves, settings) back to IndexedDB, one at a time. */
	function persist() {
		if (!window.Module || !Module.FS) return Promise.resolve();
		if (syncing) { syncAgain = true; return Promise.resolve(); }
		syncing = true;
		return syncfs(false).catch(function (e) { console.warn("saving to browser storage failed", e); })
			.then(function () {
				syncing = false;
				if (syncAgain) { syncAgain = false; return persist(); }
			});
	}

	function exists(path) {
		try { Module.FS.stat(path); return true; } catch (e) { return false; }
	}

	/* Case-insensitive look-up in /game, so data.mix and DATA.MIX both count. */
	function present(name) {
		var want = name.toUpperCase();
		return Module.FS.readdir(MOUNT).some(function (n) { return n.toUpperCase() === want; });
	}

	/* Fetch one file into /game. Returns false for a missing optional file. */
	function fetchFile(name, isRequired, index, count) {
		var url = new URL(name, new URL(dataUrl, location.href)).href;
		return fetch(url, { credentials: credentials, cache: "no-store" }).then(function (res) {
			if (!res.ok) {
				if (!isRequired && res.status === 404) return false;
				throw new Error(name + ": the server answered " + res.status + " " + res.statusText);
			}
			var total = Number(res.headers.get("Content-Length")) || 0;
			var label = "Downloading " + name + " (" + (index + 1) + " of " + count + ")";
			status(label + "...");
			if (!res.body || !res.body.getReader) {
				return res.arrayBuffer().then(function (b) { return new Uint8Array(b); });
			}
			var reader = res.body.getReader();
			var chunks = [], received = 0;
			var whole = total ? new Uint8Array(total) : null;
			function pump() {
				return reader.read().then(function (r) {
					if (r.done) return;
					var v = r.value;
					if (whole && received + v.length <= total) whole.set(v, received);
					else { if (whole) { chunks.push(whole.subarray(0, received)); whole = null; } chunks.push(v); }
					received += v.length;
					status(label + ": " + mb(received) + (total ? " of " + mb(total) : ""));
					progress(received, total || null);
					return pump();
				});
			}
			return pump().then(function () {
				if (whole && received === total) return whole;
				if (whole) chunks.push(whole.subarray(0, received));
				var out = new Uint8Array(received), at = 0;
				chunks.forEach(function (c) { out.set(c, at); at += c.length; });
				return out;
			});
		}).then(function (data) {
			if (data === false) return false;
			if (!data.length) throw new Error(name + " is empty on the server.");
			Module.FS.writeFile(MOUNT + "/" + name.toUpperCase(), data);
			return true;
		});
	}

	function prepareFiles() {
		var FS = Module.FS;
		if (!exists(MOUNT)) FS.mkdir(MOUNT);
		FS.mount(Module.IDBFS || FS.filesystems.IDBFS, {}, MOUNT);
		status("Reading files stored in this browser...");
		return syncfs(true).then(function () {
			var wanted = required.map(function (n) { return [n, true]; })
				.concat(optional.map(function (n) { return [n, false]; }));
			var stamp = MOUNT + "/.optional-checked";
			if (exists(stamp)) wanted = wanted.filter(function (w) { return w[1]; });
			var missing = wanted.filter(function (w) { return !present(w[0]); });
			var chain = Promise.resolve(), got = 0;
			missing.forEach(function (w, i) {
				chain = chain.then(function () { return fetchFile(w[0], w[1], i, missing.length); })
					.then(function (ok) { if (ok) got++; });
			});
			return chain.then(function () {
				progress(0, null);
				if (!exists(stamp)) FS.writeFile(stamp, "");
				if (!present("REDALERT.INI")) FS.writeFile(MOUNT + "/REDALERT.INI", "");
				if (got) status("Saving the files in this browser...");
				return persist();
			});
		});
	}

	function finished(text, isError) {
		if (!running) return;
		running = false;
		persist();
		if (lastMessage) { text = lastMessage + "\n\n" + text; isError = true; }
		if (/data files were not found/.test(lastMessage)) {
			text += "\nThe page looks for them at " + new URL(dataUrl, location.href).href +
				" (dataUrl in config.js). Use \"Forget stored files\" after fixing the files there.";
		}
		status(text, isError);
		panel.hidden = false;
		startBtn.disabled = true;
		startBtn.textContent = "Reload to play again";
	}

	function start() {
		startBtn.disabled = true;
		forgetBtn.disabled = true;
		if (navigator.storage && navigator.storage.persist) navigator.storage.persist().catch(function () {});
		status("Loading the game...");
		loadScript("game.js")
			.then(function () { return runtimeReady; })
			.then(prepareFiles)
			.then(function () {
				Module.FS.chdir(MOUNT);
				status("");
				panel.hidden = true;
				canvas.focus();
				running = true;
				setInterval(function () { if (running) persist(); }, 30000);
				Module.callMain([]);
			})
			.catch(function (e) {
				console.error(e);
				progress(0, null);
				var hint = /server answered 40[13]/.test(e.message)
					? "\nCheck that you are signed in to the server that holds your files."
					: /Failed to fetch|NetworkError|Load failed/.test(e.message)
						? "\nCheck dataUrl in config.js, and that the server is reachable from this browser."
						: "";
				status("Could not start: " + e.message + hint, true);
				startBtn.disabled = false;
				startBtn.textContent = "Try again";
				forgetBtn.disabled = false;
			});
	}

	function forget() {
		if (!confirm("Remove the game files, saved games and settings stored in this browser?")) return;
		var req = indexedDB.deleteDatabase(MOUNT);
		req.onsuccess = function () { status("Stored files removed. They will be downloaded again on the next start."); };
		req.onerror = function () { status("Could not remove the stored files.", true); };
		req.onblocked = function () { status("Close other tabs of this page, then try again.", true); };
	}

	document.addEventListener("visibilitychange", function () {
		if (document.visibilityState === "hidden" && running) persist();
	});
	window.addEventListener("pagehide", function () { if (running) persist(); });

	startBtn.addEventListener("click", start);
	forgetBtn.addEventListener("click", forget);
	if (!window.GAME_CONFIG) {
		status("config.js is missing: copy config.example.js to config.js and set dataUrl.", true);
	}
})();
