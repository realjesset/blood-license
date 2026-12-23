---
name: blood-license
description: Add offline licenses to a Mac app written in Blood, so it only runs with a license made for that Mac, with an optional end date. Also covers making, renewing and revoking licenses and shipping encrypted programs. Use when the user wants license keys, activation, a paywall, trials or copy protection in a Blood app, or when a project depends on the `license` package.
---

# Add licenses to a Blood app

Do all the steps yourself. Ask the user only what is marked **Ask**. The result: without a license the app shows this Mac's code and stops, and with one it runs as before.

## 1. Look first

- Find the `package.blood` with an `entry`. That package is the app. If several have one, the app is the one the user opens.
- Find the app's name as its users know it, such as `CFBundleName` or the window's title. It names the keys, so use exactly the same name every time. **Ask** if you can't find one.
- Stop and say so if the app isn't for macOS on Apple Silicon. Nothing else is supported yet.

## 2. Install the seller's tool

<!-- x-release-please-start-version -->
```sh
(f=$(mktemp) && curl -fsSL https://github.com/realjesset/blood-license/raw/v0.1.0/tools/install.sh -o "$f" && sh "$f"; rm -f "$f")
export PATH="$HOME/.local/bin:$HOME/.blood/bin:$PATH"
```
<!-- x-release-please-end -->

## 3. Make the keys

If `BLOOD_LICENSE_DIR` is set, someone is trying things out. **Ask** before going on, because the keys would go there and not where they are kept for good.

```sh
blood-license "APP NAME" init
```

It prints the folder that holds the secret keys. It never replaces keys that exist. **Never read, print, copy or commit that folder.**

## 4. Add the package

In the app's folder:

<!-- x-release-please-start-version -->
```sh
blood pkg add github:realjesset/blood-license@v0.1.0 --path license --name license --caps .Clock --caps .Fs --allow-ffi
blood pkg lock
blood-license "APP NAME" export trust.blood NAMESPACE
```
<!-- x-release-please-end -->

`NAMESPACE` is the one that the app's entry file declares. Put `trust.blood` beside that file and commit it. It holds nothing secret.

If the app's `package.blood` lists `caps`, it needs `.Clock`, `.Env`, `.Fs`, `.Net`, `.Process` and `.Stdio` there, because the app provides `std.sys.Host`.

## 5. Ask for a license at the start

Add this file as `licensed.blood` beside the entry file, with the app's namespace and name filled in:

```blood
namespace NAMESPACE

/// This Mac's license. Its key and license are kept in the app's own data folder.
fn license_desk() -> license.Desk needs { std.sys.Env } {
    let home = std.sys.home_dir() ?? "."
    license.Desk.new(std.path.join(home, "Library/Application Support/APP NAME"), license.Trust.new(LICENSE_KEY, REVOKED))
}
```

If the app already has a data folder, use that instead.

Then wrap `main`, keeping everything the app already provides:

```blood
provide { std.sys.Host, license.Security } { provide { license.Crypto.System } {
    // what main did before
} }
```

**A command-line app** checks before it does anything else. Add `--license TEXT` for entering one and `--new-license-code`, which prints `desk.new_mac_code()?`, in the way the app handles its other options:

```blood
/// Whether the app may run. `entered` is a license that the user just gave.
fn is_licensed(entered: Option<str>) -> bool needs { license.Crypto, std.sys.Clock, std.sys.Env, std.sys.Fs, std.sys.Stdio } fails { license.CryptoFailed, std.sys.IoError } {
    let desk = license_desk()
    // Fails when this Mac's key can't be used, and then the check says so.
    let code: Option<str> = try desk.mac_code()
    let state = if entered is .Some(text) { desk.install(text)? } else { desk.check() }
    if state is .Valid(_) { return true }
    std.sys.Stdio.eprintln(state.message())
    if state is .KeyUnusable {
        std.sys.Stdio.eprintln("For a new code, use --new-license-code.")
    } else if code is .Some(c) {
        std.sys.Stdio.eprintln("This Mac's code: $c")
    }
    false
}
```

**An app with a window** shows a license screen in place of its own view while `check` isn't `.Valid`. It needs `state.message()`, the Mac code with a button that copies it, a text field for the license, a button that calls `desk.install(text)`, and only for `.KeyUnusable` a button that calls `desk.new_mac_code()`. Follow how the app already does its fields, messages and slow work. Call `desk` where the app does its other file work, never while drawing.

Rules for both:

- Call `desk.mac_code()` before `check`. It makes this Mac's key the first time.
- In an app that stays open, check again every ten minutes or so, and before starting the work that is paid for.
- **Never stop work that is already running** because a license ended.
- If a check in a running app says `.KeyUnusable` after `.Valid`, check again for up to an hour before asking for a license. It can pass by itself, but don't ignore it for good.
- Only call `desk.new_mac_code()` when the user clicks something for it. It ends the license they have.
- Don't change the app's exit codes or output when there is a license.

## 6. Prove it

Run the app with a throwaway home, `HOME=$(mktemp -d)`, so that the user's own data stays as it is:

1. `blood check`, `blood lint` and `blood test` pass as before.
2. Build it. Run it without a license: it shows the code and doesn't start.
3. Run it with `--license nonsense`: it says the license isn't complete.
4. Leave the last step to the user, because it uses their keys: start the app **normally**, run `blood-license "APP NAME"`, paste the code the app shows on the page that opens, and enter the license in the app. The codes from your throwaway home are worthless.

## 7. Tell the user

- What you changed, and what you saw in step 6.
- To back up the folder from step 3. **If it is lost, they can't make licenses for this app again.**
- To run `blood-license "APP NAME"` to make licenses, and `blood-license "APP NAME" export …` before each release, so that revoked Macs are refused by it.
- That a license can't be revoked on a Mac before its last day unless the app is updated, so an end date is wise.
- That someone with a license can still copy or change the app. If they need more, offer to [ship parts of it encrypted](https://github.com/realjesset/blood-license/blob/main/docs/add-to-your-app.md#4-lock-your-programs-optional).
