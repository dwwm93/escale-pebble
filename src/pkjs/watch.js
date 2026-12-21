/*
 * The next departure from Escale's watch.json (docs/watch-json.md), as the watch shows
 * it. Pure functions, run on the phone by PebbleKit JS and in the tests by node.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

var FORMAT = 1;

function pad(n) {
    return (n < 10 ? "0" : "") + n;
}

/* "11:52", in the time zone of the departure's own offset ("+01:00"), not the phone's. */
function localTime(iso) {
    var m = /T(\d{2}):(\d{2})/.exec(iso || "");
    return m ? m[1] + ":" + m[2] : "";
}

/* The departures still to come at `now` (a Date), the earliest first. */
function coming(file, now) {
    if (!file || file.format !== FORMAT || !Array.isArray(file.departures)) {
        return [];
    }
    return file.departures
        .filter(function (d) { return d && typeof d.leaves === "string" && !isNaN(Date.parse(d.leaves)); })
        .filter(function (d) { return Date.parse(d.leaves) >= now.getTime(); })
        .sort(function (a, b) { return Date.parse(a.leaves) - Date.parse(b.leaves); });
}

/* What the watch is sent for the next departure: AppMessage keys and short strings. */
function message(file, now) {
    if (!file || file.format !== FORMAT) {
        return { STATUS: "Update Escale: unknown watch.json" };
    }
    var next = coming(file, now)[0];
    if (!next) {
        return { STATUS: "No departure to come" };
    }
    var code = next.code && typeof next.code.data === "string" ? next.code : null;
    return {
        TITLE: String(next.title || "").substring(0, 40),
        WHEN: localTime(next.leaves),
        ROUTE: [next.from, next.to].filter(Boolean).join(" → ").substring(0, 80),
        PLATFORM: next.platform ? "Platform " + next.platform : "",
        CODE: code ? code.data.substring(0, 400) : "",
        CODE_FORMAT: code ? String(code.format || "") : "",
        STATUS: ""
    };
}

/* Where Escale writes the file in the user's Nextcloud (WebDAV). */
function fileUrl(server, login) {
    var base = String(server || "").replace(/\/+$/, "");
    if (!/^https?:\/\//.test(base)) {
        base = "https://" + base;
    }
    return base + "/remote.php/dav/files/" + encodeURIComponent(login) + "/Escale/watch.json";
}

var B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/* Base64 of a string's UTF-8 bytes: `btoa` is not known to be in PebbleKit JS. */
function base64(text) {
    var bytes = unescape(encodeURIComponent(text));
    var out = "";
    for (var i = 0; i < bytes.length; i += 3) {
        var a = bytes.charCodeAt(i), b = bytes.charCodeAt(i + 1), c = bytes.charCodeAt(i + 2);
        var n = (a << 16) | ((b || 0) << 8) | (c || 0);
        out += B64[(n >> 18) & 63] + B64[(n >> 12) & 63];
        out += i + 1 < bytes.length ? B64[(n >> 6) & 63] : "=";
        out += i + 2 < bytes.length ? B64[n & 63] : "=";
    }
    return out;
}

module.exports = {
    base64: base64, FORMAT: FORMAT, coming: coming, message: message, fileUrl: fileUrl, localTime: localTime };
