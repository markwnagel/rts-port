/*
 * Copy this file to config.js and edit it. config.js is not committed
 * (see .gitignore): it says where your game files are.
 *
 * dataUrl: the folder that holds your .MIX files, ending in "/". Use a
 * location only you can reach: the same private server that hosts this page,
 * behind a login (your browser sends the login with each request), or a
 * private network such as Tailscale. Relative URLs are resolved against this
 * page. Never put the game's data files anywhere public: they are EA's
 * copyrighted data, and owning the game does not permit sharing them.
 */
window.GAME_CONFIG = {
	dataUrl: "data/",

	// Required files, then optional ones (Counterstrike and Aftermath).
	required: ["REDALERT.MIX", "MAIN.MIX"],
	optional: ["EXPAND.MIX", "EXPAND2.MIX", "HIRES1.MIX", "LORES1.MIX"],

	// "include": send cookies / HTTP auth to dataUrl (also needed for another
	// origin, which must then allow credentialed CORS). "same-origin": only
	// when dataUrl is on this page's server.
	credentials: "include"
};
