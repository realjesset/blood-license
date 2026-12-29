# Work on this package

```sh
tools/blood.sh  # once, installs the version of Blood that workspace.blood names
tools/check.sh
```

The second one type-checks, lints and runs the tests, in under a minute. The tests use the real Security framework and Secure Enclave, so they need an Apple Silicon Mac. They never touch your real keys. When you try the issuer by hand, set `BLOOD_LICENSE_DIR` to a throwaway folder.

| File | What's in it |
| --- | --- |
| `license/license.blood` | The format, and `judge`, which decides whether a license is valid |
| `license/desk.blood` | The files on the customer's Mac |
| `license/programs.blood` | Locking and unlocking programs |
| `license/crypto.blood` | The `Crypto` service that everything secret goes through |
| `license/security.c`, `license/mac.blood` | `Crypto` on macOS |
| `issuer/ledger.blood` | The seller's keys and list of licenses |
| `issuer/site.blood`, `issuer/page.blood` | The web page of the seller's own tool |
| `online/online.blood` | What an app does with a license key, and how it survives being stopped halfway |
| `server/store.blood` | The server's database, and every rule about licenses and places |
| `server/access.blood`, `server/api.blood`, `server/site.blood` | Logging in, the API for programs, and the addresses of the web page |
| `server/ui/` | The pages, as plain functions from what they show to HTML. `tools/preview/run.sh` draws them all with made-up data |

`tools/smoke.sh` uses a built server as a person would, and `tools/e2e.sh` plays a customer's whole story against it.

## Rules

- **No cryptography of our own, and none of Blood's.** Blood's isn't audited yet. Use Apple's, through `Crypto`.
- **No `std.Unsafe`.** Blood refuses it in packages that are fetched from Git, so a change that needs it works here and fails for everyone who installs it. Anything that follows pointers goes in `security.c`, which copies into plain buffers.
- **Pages are written with `html"..."`,** which escapes every value for the place it lands in. Don't use `raw_trusted` for anything that isn't a constant.
- **Time and trust are arguments** to `judge`, so that rules about them can be tested without a clock.
- **When in doubt, don't lock out someone who paid.**

## Supporting another system

Write a layer for the `Crypto` service. `new_mac_key` has to return a handle that is useless on any other machine, such as one from a TPM.

## Changing the format

Licenses that are out there can't be changed. New fields in `License` need a default value. Anything that older apps would misunderstand needs a new prefix instead of `LIC1`, and `read` has to keep accepting the old one.

## Moving to a new version of Blood

Blood changes often, and a new version refuses packages that are locked to an old one. Read its [release notes](https://github.com/anomalyco/blood/releases), then:

```sh
blood toolchain install X.Y.Z && blood toolchain use X.Y.Z  # writes workspace.blood, which everything else goes by
blood pkg update
blood rewrite --to X.Y.Z --from OLD.VERSION                  # shows what it would change. Add --apply to do it
tools/check.sh && tools/e2e.sh
```

Raise the version in `README.md` and in the skill too if apps now need it.

## Pull requests

- Write commits and pull request titles as [conventional commits](https://www.conventionalcommits.org): `feat:`, `fix:`, `docs:`, and `feat!:` for a change that breaks apps.
- Every pull request needs a green check.
- Anything about keys, signatures or time needs a test of the attack it stops.

## Releasing

A pull request called "chore(main): release …" is always open while there is something to release. It holds the next version number and the changelog. Merge it, and the version is tagged and published. Apps choose when to take it, by changing the version and running `blood pkg lock`.

Don't merge it with anything you aren't sure of. Keep that in its own pull request.
