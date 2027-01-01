<img src="docs/icon.png" alt="" height="180">

# Blood License

Licenses for Mac apps written in [Blood](https://github.com/anomalyco/blood). They work without the internet, end on the day you choose, and only fit the Mac they were made for. Parts of your app can ship encrypted, so that nothing but a license opens them.

## Get started

Paste this into your coding agent, in your app's folder:

<!-- x-release-please-start-version -->
```text
Read this skill and follow it to add licenses to this app. Ask me its questions first.
https://github.com/realjesset/blood-license/blob/v0.3.0/skills/blood-license/SKILL.md
```
<!-- x-release-please-end -->

It asks how you want to sell: with or without the internet, forever or for a time, on how many Macs, and how well to protect the code. Then it installs what is needed, makes your keys, builds that into your app, and tells you what is left to do.

Or do it yourself:

<!-- x-release-please-start-version -->
```sh
(f=$(mktemp) && curl -fsSL https://github.com/realjesset/blood-license/raw/v0.3.0/tools/install.sh -o "$f" && sh "$f"; rm -f "$f")
export PATH="$HOME/.local/bin:$PATH"
blood-license "Your App" init
blood pkg add github:realjesset/blood-license@v0.3.0 --path license --name license --caps .Clock --caps .Fs --allow-ffi
```
<!-- x-release-please-end -->

and go on with [Add it to your app](docs/add-to-your-app.md). You need a Mac with Apple Silicon, Apple's command line tools and [Blood](https://github.com/anomalyco/blood#get-started) 0.0.26 or newer.

## How it works

Choose one, or offer both:

- **Offline:** there is no server to run. Your customer sends you a code, and you send back a license.
- **License keys:** your customer types a key, and the app gets its license by itself. You host [a small server](docs/host-the-server.md), and can suspend a license or allow it on several Macs.

This is the offline way. [License keys](docs/license-keys.md) shows the other one.

```mermaid
sequenceDiagram
  participant C as Customer's app
  participant S as Your issuer page
  C->>S: Mac code (by e-mail, phone, anything)
  S->>C: License, signed and made for that Mac
  C->>C: Checks it and opens the locked programs
```

| Folder | What's in it |
| --- | --- |
| [`license/`](license) | The package your app uses |
| [`issuer/`](issuer) | Your own tool: a web page for making licenses, and the command that locks programs |
| [`online/`](online) | For apps whose customers type a key |
| [`server/`](server) | The license server: a web page, an API and activation |
| [`example/`](example), [`online/example/`](online/example) | The smallest apps that need a license, without and with keys |
| [`skills/`](skills) | What your coding agent reads |

## Read on

- [Add it to your app](docs/add-to-your-app.md)
- [Make, renew and revoke licenses](docs/make-licenses.md)
- [License keys and the API](docs/license-keys.md)
- [Host the license server](docs/host-the-server.md)
- [What it protects against, and what it can't](docs/security.md)
- [Work on this package](docs/develop.md)

> Blood is pre-alpha, and no human security firm has audited this package. Read [what it can't stop](docs/security.md#what-it-cant-stop) before you rely on it.

[MIT license](LICENSE.md)
