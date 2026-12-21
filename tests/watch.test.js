// The phone side's logic, on node's test runner. SPDX-License-Identifier: GPL-3.0-or-later
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const watch = require("../src/pkjs/watch");

const example = JSON.parse(fs.readFileSync(path.join(__dirname, "../example/watch.json"), "utf8"));

test("the next departure, as the watch shows it", () => {
    const now = new Date("2026-12-22T09:00:00+01:00");
    assert.deepStrictEqual(watch.message(example, now), {
        TITLE: "TGV INOUI 6613",
        WHEN: "11:52",
        ROUTE: "Paris Gare de Lyon → Lyon Part-Dieu",
        PLATFORM: "Platform 13",
        CODE: "ESCALE-DEMO-TGV6613-JANE-DOE",
        CODE_FORMAT: "qr",
        STATUS: ""
    });
});

test("a departure gone is skipped, at the place's own time", () => {
    const msg = watch.message(example, new Date("2026-12-22T12:00:00+01:00"));
    assert.strictEqual(msg.TITLE, "Tate Modern");
    assert.strictEqual(msg.WHEN, "11:00"); // London time, not the phone's
    assert.strictEqual(msg.PLATFORM, "");
    assert.strictEqual(msg.CODE_FORMAT, "aztec");
});

test("nothing to come, or a format it does not know, is said", () => {
    assert.deepStrictEqual(watch.message(example, new Date("2027-01-01T00:00:00Z")), {
        STATUS: "No departure to come"
    });
    assert.match(watch.message({ format: 2, departures: [] }, new Date()).STATUS, /Update Escale/);
});

test("the file's address in Nextcloud", () => {
    assert.strictEqual(
        watch.fileUrl("cloud.example.org/", "jane doe"),
        "https://cloud.example.org/remote.php/dav/files/jane%20doe/Escale/watch.json"
    );
});

test("base64 as the Authorization header wants it", () => {
    assert.strictEqual(watch.base64("jane:pässword1"), Buffer.from("jane:pässword1").toString("base64"));
    assert.strictEqual(watch.base64("ab"), Buffer.from("ab").toString("base64"));
});

test("the settings page round-trips its values, escaped", () => {
    const config = require("../src/pkjs/config");
    const url = config.page({ server: 'a"b', login: "jane", password: "<pw>" });
    assert.ok(url.startsWith("data:text/html;charset=utf-8,"));
    const html = decodeURIComponent(url.split(",").slice(1).join(","));
    assert.ok(html.includes("value=\"a&quot;b\"") && html.includes("&lt;pw&gt;"));
    const back = config.read(encodeURIComponent(JSON.stringify({ server: " cloud.example.org ", login: "jane", password: "x" })));
    assert.deepStrictEqual(back, { server: "cloud.example.org", login: "jane", password: "x" });
    assert.strictEqual(config.read(""), null);
    assert.strictEqual(config.read("not json"), null);
});
