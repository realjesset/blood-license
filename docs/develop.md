# Work on this package

```sh
tools/check.sh
```

It type-checks, lints and runs the tests, in about ten seconds. The tests use the real Security framework and Secure Enclave, so they need an Apple Silicon Mac. They never touch your real keys. When you try the issuer by hand, set `BLOOD_LICENSE_DIR` to a throwaway folder.

| File | What's in it |
| --- | --- |
| `license/license.blood` | The format, and `judge`, which decides whether a license is valid |
| `license/desk.blood` | The files on the customer's Mac |
| `license/programs.blood` | Locking and unlocking programs |
| `license/crypto.blood` | The `Crypto` service that everything secret goes through |
| `license/security.c`, `license/mac.blood` | `Crypto` on macOS |
| `issuer/ledger.blood` | The seller's keys and list of licenses |
| `issuer/site.blood`, `issuer/page.blood` | The web page |

## Rules

- **No cryptography of our own, and none of Blood's.** Blood's isn't audited yet. Use Apple's, through `Crypto`.
- **No `std.Unsafe`.** Blood refuses it in packages that are fetched from Git, so a change that needs it works here and fails for everyone who installs it. Anything that follows pointers goes in `security.c`, which copies into plain buffers.
- **Time and trust are arguments** to `judge`, so that rules about them can be tested without a clock.
- **When in doubt, don't lock out someone who paid.**

## Supporting another system

Write a layer for the `Crypto` service. `new_mac_key` has to return a handle that is useless on any other machine, such as one from a TPM.

## Changing the format

Licenses that are out there can't be changed. New fields in `License` need a default value. Anything that older apps would misunderstand needs a new prefix instead of `LIC1`, and `read` has to keep accepting the old one.

## Pull requests

- Write commits and pull request titles as [conventional commits](https://www.conventionalcommits.org): `feat:`, `fix:`, `docs:`, and `feat!:` for a change that breaks apps.
- Every pull request needs a green check.
- Anything about keys, signatures or time needs a test of the attack it stops.

## Releasing

A pull request called "chore(main): release …" is always open while there is something to release. It holds the next version number and the changelog. Merge it, and the version is tagged and published. Apps choose when to take it, by changing the version and running `blood pkg lock`.

Don't merge it with anything you aren't sure of. Keep that in its own pull request.
