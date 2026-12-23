# License keys and the API

With [a license server](host-the-server.md), a customer types a key such as `K7QF2-9XWPM-3HRTC-V8NDL-Y5BJG`, and your app gets a license for their Mac by itself.

```mermaid
sequenceDiagram
  participant A as App
  participant S as License server
  A->>S: Key and Mac code
  S->>A: License for this Mac, good for 30 days
  Note over A: Works without the internet
  A->>S: Checks in when a week is left
  S->>A: License for another 30 days
```

- **Check-in days** say how long the app works without reaching the server. Suspending a license takes that long to reach every Mac, and up to a day and a half more, so that nobody is cut off by a time zone. A change of the days counts from the next check-in. Without check-in days it never has to go online again, and suspending can't reach it.
- **Customers who can't go online** send you their Mac code, and you make a license for it on the page of their license key.
- **Moving to another Mac** frees the place at once, but the old Mac can go on until its days are over. So that one place isn't enough for any number of Macs, a license can be activated on as many Macs as it has places, and four times more, within 30 days or the days without a check-in, whichever is longer. A Mac that comes back after it was removed doesn't count again, but can't do so without end: 20 times for each of them. Without check-in days, that is for good. You can always add one yourself on its page.
- **Entering another key** on a Mac frees the place of the one from before.
- **Renewing:** move the last day on the license's page. Apps fetch it by themselves in the last week.
- **Features** are words such as `pro`. Your app asks `license.has("pro")`.

## In your app

Do [the offline steps](add-to-your-app.md) first, with the trust file from the product's page on the server. Then:

```sh
blood pkg add github:realjesset/blood-license@v0.2.0 --path online --name license.online --caps .Clock --caps .Fs --caps .Process --allow-ffi # x-release-please-version
blood pkg lock
```

```blood
let server = license.online.Server { address: "https://licenses.example.com", product: "your-app" }

// The user typed a key.
match license.online.activate(desk, server, key, "Ada's MacBook")? {
    .Answered { state } => show(state.message())
    .Refused { message, .. } => show(message)
    .Unreachable => show("The license server can't be reached. Try again later.")
}

// When the app starts, and once a day.
let _ = license.online.check_in(desk, server, "Ada's MacBook")?

// Whatever the server said, this decides.
let state = desk.check()
```

`desk.check()` can now also say `.CheckInDue`: the license may be fine, but the app hasn't reached the server for too long. [`online/example`](../online/example/main.blood) is a complete app.

To enter a license that you made by hand, use `license.online.install(desk, text)`. It also forgets the key from before, so that the next check-in doesn't put the old license back.

These calls wait for the network, for up to ten seconds. Don't make them while drawing a window. They use the `curl` that comes with macOS, because Blood's own HTTPS isn't audited yet. The license itself is signed, so nobody on the way can change it.

## The API

Everything is JSON over HTTPS. Errors look like `{"code": "too_many_devices", "message": "This license is already used on another Mac."}`. Go by `code` in programs, and show `message` to people.

### For apps

| Request | Body | Answer |
| --- | --- | --- |
| `POST /v1/activate` | `product`, `key`, `mac`, `label` | `{"license": "LIC1…"}`. The same Mac may ask again. With `"check_in": true` it never takes a new place |
| `POST /v1/deactivate` | `product`, `key`, `mac` | `{"ok": true}`. Frees the place, also if that was done before |

| Code | Status | |
| --- | --- | --- |
| `unknown_key` | 404 | No such key for this product |
| `suspended` | 403 | You suspended it |
| `ended` | 403 | Its last day is over |
| `too_many_devices` | 403 | It is used on as many Macs as it allows |
| `removed` | 403 | A check-in from a Mac that you removed. Entering the key again brings it back |
| `offline_device` | 403 | You made its license by hand, so only you can free its place |
| `too_many_moves` | 403 | It was moved to new Macs too often |
| `bad_mac` | 422 | Not a complete Mac code |

### For your store or scripts

Make a token on the settings page and send it as `Authorization: Bearer blt_…`.

| Request | |
| --- | --- |
| `POST /v1/licenses` | Makes a license. Needs `product` and `name`. May have `email`, `note`, `features` (a list), `max_devices` (1), `last_day` (`"2027-12-31"`, or `""` for never) `check_in_days` (30, or 0 for never) and `reference` |
| `GET /v1/licenses?q=&product=&page=` | Finds licenses, 50 on a page, without their Macs |
| `GET /v1/licenses/{id}` | One license, with its Macs |
| `POST /v1/licenses/{id}/suspend` | Suspends it |
| `POST /v1/licenses/{id}/allow` | Allows it again |

Such as from the webhook of your payment provider:

```sh
curl https://licenses.example.com/v1/licenses \
  -H "Authorization: Bearer $TOKEN" -H "Content-Type: application/json" \
  -d '{"product": "your-app", "name": "Ada Lovelace", "email": "ada@example.com", "last_day": "2027-12-31", "reference": "order-1042"}'
```

The answer has the `key` to send to your customer. Payment providers report a sale more than once. With the same `reference`, you get the same license again instead of a second one.
