# Escale for Pebble — prototype

A Pebble watch app for [Escale](https://github.com/jaegerbobomb/escale): the next
departure of your trip (time, train or event, stations, platform) and, on **Select**,
its ticket's code. A spike for jaegerbobomb/escale#160, not a release.

## How it works

- **The phone side** (`src/pkjs`, PebbleKit JS, run by the Pebble app on the phone)
  reads `Escale/watch.json` from your Nextcloud with a plain WebDAV `GET` and an app
  password, and sends the next departure to the watch. The format is in
  [docs/watch-json.md](docs/watch-json.md).
- **The watch** (`src/c`, C) shows it, and keeps the last departure it got, so it shows
  offline too. **Up** asks the phone again.
- **The code**: QR codes only, drawn with
  [Project Nayuki's QR Code generator](https://github.com/nayuki/QR-Code-generator)
  (MIT, vendored unchanged in `src/c/vendor`). Aztec (most train tickets) and PDF417
  (boarding passes) say "show it in Escale" for now.
- **Settings**: server, login and app password, on a page the Pebble app opens (a
  `data:` URL: nothing is hosted). They stay in the app's storage on the phone.

Escale does not write `watch.json` yet: that is a story to come in Escale. To try the
prototype, put `example/watch.json` there by hand, with dates in the future.

Watches: Pebble 2 Duo (flint), Pebble Time 2 (emery), Pebble Round 2 (gabbro), and the
older basalt, chalk, diorite. Not aplite.

## Build

```sh
uv tool install pebble-tool --python 3.13
pebble sdk install latest
npm test        # the phone side's logic, on node
pebble build    # build/escale-pebble.pbw
```

CI does the same on every push and keeps the `.pbw` as an artifact.

## Not checked yet

- On a watch or in the emulator: nothing. The app builds for every platform; the
  emulator did not start its phone bridge in the dev container.
- That PebbleKit JS sends the `Authorization` header and reaches a Nextcloud.
- That a gate's scanner reads a QR code from the e-paper screen.

## Licence

GPL-3.0-or-later, as Escale (`LICENSE`). `src/c/vendor/qrcodegen.*`: MIT, Project Nayuki.
