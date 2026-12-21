# watch.json, format 1

What Escale writes for its watch companions, at
`<Nextcloud>/remote.php/dav/files/<login>/Escale/watch.json`, next to the documents it
already keeps there. One small JSON file, so that a watch app's phone side needs a plain
`GET` with an app password: no CalDAV, no iCalendar.

Status: a **proposal** of the prototype. Escale does not write it yet: that is a story
to come in Escale (see jaegerbobomb/escale#160). Until then, put the file there by hand,
for example `example/watch.json` with dates in the future.

```json
{
  "format": 1,
  "written": "2026-12-21T09:00:00+01:00",
  "departures": [
    {
      "title": "TGV INOUI 6613",
      "leaves": "2026-12-22T11:52:00+01:00",
      "from": "Paris Gare de Lyon",
      "to": "Lyon Part-Dieu",
      "platform": "13",
      "code": { "format": "qr", "data": "…" }
    }
  ]
}
```

| Field | | |
|---|---|---|
| `format` | required | `1`. A reader refuses another value rather than guess. |
| `written` | | When Escale wrote the file (ISO 8601). |
| `departures` | required | The coming departures of the current and the next trip, any order. |
| `title` | required | As Escale's timeline names the booking: a train's number, an event's name. |
| `leaves` | required | ISO 8601 with the place's offset: the watch shows the time as written. |
| `from`, `to` | | Station, airport, venue. |
| `platform` | | The booked platform or gate, or the live one when Escale knows it. |
| `code` | | The ticket's barcode: `format` is `qr`, `aztec`, `pdf417` or `code128`, as Escale's tickets (`ticketToken`); `data` is its content. |

Nothing else about the traveller is in the file: no names, no references.
