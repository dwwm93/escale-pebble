/*
 * The phone side: reads Escale/watch.json from the user's Nextcloud with an app
 * password, and sends the next departure to the watch.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

var config = require("./config");
var watch = require("./watch");

var SETTINGS = "escale-settings";

// The settings stay on the phone, in this app's localStorage; nothing is sent to the
// watch but the departure.
function settings() {
    try {
        return JSON.parse(localStorage.getItem(SETTINGS) || "{}");
    } catch (e) {
        return {};
    }
}

function send(dict) {
    Pebble.sendAppMessage(dict, function () {}, function (e) {
        console.log("send failed: " + JSON.stringify(e));
    });
}

function refresh() {
    var s = settings();
    if (!s.server || !s.login || !s.password) {
        send({ STATUS: "Open the settings in the Pebble app" });
        return;
    }
    var request = new XMLHttpRequest();
    request.open("GET", watch.fileUrl(s.server, s.login));
    // set by hand: credentials given to open() are not sent everywhere
    request.setRequestHeader("Authorization", "Basic " + watch.base64(s.login + ":" + s.password));
    request.timeout = 15000;
    request.onload = function () {
        if (request.status === 404) {
            send({ STATUS: "No watch.json yet: sync Escale" });
        } else if (request.status !== 200) {
            send({ STATUS: "Nextcloud answered " + request.status });
        } else {
            var file;
            try {
                file = JSON.parse(request.responseText);
            } catch (e) {
                send({ STATUS: "watch.json is not readable" });
                return;
            }
            send(watch.message(file, new Date()));
        }
    };
    request.onerror = request.ontimeout = function () {
        send({ STATUS: "No network" });
    };
    request.send();
}

Pebble.addEventListener("ready", refresh);
Pebble.addEventListener("appmessage", refresh); // the watch asks again
Pebble.addEventListener("showConfiguration", function () {
    Pebble.openURL(config.page(settings()));
});
Pebble.addEventListener("webviewclosed", function (e) {
    var saved = config.read(e && e.response);
    if (saved) {
        localStorage.setItem(SETTINGS, JSON.stringify(saved));
        refresh();
    }
});
