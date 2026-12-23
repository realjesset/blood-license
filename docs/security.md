# What it protects against, and what it can't

## How it works

- **Your signing key** (P-256) signs every license. Your app holds only the public half, so nobody else can make or change one.
- **Each Mac has a key in its Secure Enclave.** The Mac code is its public half. The private half can't leave that Mac.
- **Your content key** opens your locked programs. A license carries it encrypted for one Mac.
- **The latest time seen** is written down and signed with the Mac's key. Licenses end by that time or by the clock, whichever is later.

Signatures are ECDSA with SHA-256. Encryption is ECIES with AES-GCM. All of it is Apple's Security framework.

## What it stops

| Attempt | Why it fails |
| --- | --- |
| Making up a license, or changing its name or last day | The signature no longer fits |
| Using a license on another Mac | The key it needs is in the first Mac's Secure Enclave |
| Turning back the clock | The latest time seen counts, and time goes on from there |
| Editing or deleting the file with that time | It is signed, and the license is useless without it |
| Reading or starting locked programs without a license | They are encrypted |

## How hard is it to crack?

| What you do | What a cracker without a license has to do |
| --- | --- |
| Only check the license | Change one place in the program. Not hard for someone with experience |
| Also strip names and check near the paid work | Find and change several places |
| Also lock programs or data | Get hold of a valid license first. What is encrypted can't be guessed or patched in |

Mangling the code itself isn't part of this package. It would slow down reading, but the code would still all be there. Encryption leaves it out.

## What it can't stop

No licensing can stop someone who controls the computer the app runs on. Know what is left:

- **A customer with a license can copy your program out of memory or from the folder it runs in**, and remove the checks. That copy then works for others. Locking means they need a license to start with. It doesn't make it impossible.
- **Time can be held back by someone who works at it:** by putting back an older copy of the app's data folder, by making its file read-only, by setting the clock back again before every start or while the app isn't used, or by setting it back to when a renewal was made that they never entered.
- **Revoking doesn't reach an app that is already installed.** It counts for new licenses and your next release.
- **The issuer can't tell whether a Mac code came from a Secure Enclave.** Someone who writes their own software can send you an ordinary key. Your app won't accept a license made for it, but their software can read the content key from it.
- **Other programs of the same user** can change files in the app's folder, including unlocked programs while they run.

## Known risks

- Apple hasn't documented the attribute (`toid`) that lets an app without entitlements keep a Secure Enclave key. If a macOS update removes it, customers need new licenses.
- Blood is pre-alpha.
- Each version was reviewed by three AI models in several rounds, independently, and what they found was fixed or is listed above. That includes the license server. **No human security firm has audited it.**

## Report a problem

Use [a private report](https://github.com/realjesset/blood-license/security/advisories/new), not a public issue.
