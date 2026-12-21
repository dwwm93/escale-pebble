/*
 * The settings page, shown by the Pebble app: a data: URL, so that nothing is hosted
 * and the password goes nowhere but back to the phone's localStorage. It returns its
 * values through the classic "pebblejs://close#" URL.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

function escape(text) {
    return String(text || "").replace(/[&<>"]/g, function (c) {
        return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c];
    });
}

function page(saved) {
    var s = saved || {};
    var html =
        "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'>" +
        "<title>Escale</title><style>body{font:16px sans-serif;margin:16px}" +
        "label{display:block;margin:12px 0 4px}input{width:100%;font:inherit;padding:8px;box-sizing:border-box}" +
        "button{margin-top:20px;width:100%;padding:12px;font:inherit}</style>" +
        "<h1>Escale</h1><p>The watch reads the next departure Escale writes to your Nextcloud. " +
        "Use an app password (Nextcloud, Settings, Security).</p>" +
        "<label>Server<input id=server placeholder=cloud.example.org value=\"" + escape(s.server) + "\"></label>" +
        "<label>Login<input id=login autocapitalize=none value=\"" + escape(s.login) + "\"></label>" +
        "<label>App password<input id=password type=password value=\"" + escape(s.password) + "\"></label>" +
        "<button onclick=\"var v={};['server','login','password'].forEach(function(k){v[k]=document.getElementById(k).value});" +
        "location.href='pebblejs://close#'+encodeURIComponent(JSON.stringify(v))\">Save</button>";
    return "data:text/html;charset=utf-8," + encodeURIComponent(html);
}

/* The values the page returned, or null when it was closed without saving. */
function read(response) {
    if (!response) {
        return null;
    }
    try {
        var v = JSON.parse(decodeURIComponent(response));
        return { server: String(v.server || "").trim(), login: String(v.login || "").trim(), password: String(v.password || "") };
    } catch (e) {
        return null;
    }
}

module.exports = { page: page, read: read };
