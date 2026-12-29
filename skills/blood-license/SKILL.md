---
name: blood-license
description: Add licenses to a Mac app written in Blood, offline or with online license keys, forever or for a time, and protect its code and data from cracking. Asks the user how they want to sell, then builds that in. Also covers renewing, revoking, device limits, trials and the license server. Use when the user wants license keys, activation, a paywall, trials, subscriptions or copy protection in a Blood app, or when a project depends on the `license` package.
---

# Add licenses to a Blood app

Look at the app, **ask the user how they want to sell it**, then do all the steps yourself. The result: without a license the app shows how to get one, and with one it runs as before.

## 1. Look first

Find out what you can, so that you only ask what you can't know:

- The `package.blood` with an `entry` is the app. If several have one, the app is the one the user opens.
- The app's name as its users know it, such as `CFBundleName` or the window's title. It names the keys, so use exactly the same name every time.
- Whether it has a window or is a command-line app, whether it starts programs of its own, and which files or tables it can't do its work without.
- Whether a `trust.blood`, a `license` dependency or a license server is there already. Then this is a change, not a new setup. Keep what works.

- Which version of Blood it uses: `toolchain` in `workspace.blood` or `package.blood`, or else `blood --version`. This package needs 0.0.26 or newer. With an older one, ask the user before you upgrade the app, and follow `blood guide upgrading`.

**Stop and say so if the app isn't written in Blood, or isn't for macOS on Apple Silicon.** Nothing else is supported yet. Don't write a replacement of your own.

## 2. Ask

**Don't change or install anything before the user has answered.** Use the tool that your harness has for asking the user, with the options below to choose from: `AskUserQuestion` in Claude Code, `ask` in omp, `request_user_input` in Codex, or whatever yours is called. If there is none, write the questions as one numbered list with lettered options, end your turn and wait.

Many of these tools take at most four questions at a time, so ask in two rounds. Put the recommended option first and say in a few words what each one means for them. Leave out what the user has already told you or the app makes clear. If the user says "you decide", take the recommended ones and tell them which those were.

**Round 1, always:**

| Question | Options |
| --- | --- |
| **How should customers activate the app?** | **Offline** (recommended to start with): they send you a code, you send back a license. No server, and it never needs the internet · **Online key**: they type a key and it works at once. Needs a server that you host · **Both**: keys, and licenses by hand for Macs that can't go online. Needs the same server |
| **How long should a license last?** | **Until a date**, such as a year, and then renewed (recommended, because the date is what stops a license for certain) · **Forever** once activated · **A trial first**, then one of the others |
| **What should happen without a license?** | **The app doesn't start**, and shows the license screen (recommended) · **It opens, but without the paid features**. Ask which those are · **It opens files, but can't change or make any** |
| **How well should it be protected from cracking?** | **Encrypt what matters** (recommended): the app is missing something until a license opens it. Say what you found in step 1 that would suit · **Check only**: quick to add, and someone with experience can take it out |

**Round 2, only what fits the answers:**

| Ask if | Question | Options |
| --- | --- | --- |
| Online or both | **Where will the license server run?** | It is there already (ask for its address) · Docker on my own server · A platform such as Fly.io or Railway · Decide later, and try it on this Mac for now |
| Online or both | **How long may the app go without the internet?** This is also how long a suspended license still works. One made by hand for a Mac that never goes online can't be suspended at all, only given a last day | 30 days (recommended) · 7 days · 90 days · Forever. Suspending then never reaches it, and each license can only be used on four more Macs in all than it allows at once |
| Online or both | **On how many Macs may one license be used?** | 1 · 2 · 5 · It differs, so I choose for each license |
| Online or both | **How are licenses made when someone buys?** | By hand on the web page · By my shop, through the API |
| Online or both | **Are there editions, such as Pro?** | No · Yes. Ask for their names and what each unlocks |
| A trial | **How long is the trial?** | 14 days · 7 days · 30 days |
| Encrypt | **May I move this into an encrypted file?** Name the files, tables or programs you found | Yes · Only some of it · Nothing suits, check only |
| The name isn't clear | **What is the app called for its users?** | The names you found |

Offline licenses are for one Mac each, so there is nothing to ask about their number. Then repeat the choices in a few lines, and go on without waiting unless two of them don't fit together.

### What the answers mean

| Answer | What you do |
| --- | --- |
| Offline | Steps 3 to 6, 8 to 11 |
| Online key, or both | All steps |
| Until a date | Nothing in the app. The seller chooses the last day of each license. Tell them where |
| Forever | Nothing in the app. The seller leaves the last day empty. Tell them that such a license can't be stopped on a Mac that never checks in |
| A trial | A trial is a license with a near last day. The app can't start one by itself, because deleting its files would start it again. Tell the seller to hand it out like any other, or to have their site make it through the API |
| Paid features only | `is_licensed` guards those features instead of the start |
| Only opens files | The same, for everything that changes or makes a file |
| Editions | Check `l.has("pro")` on the license in `.Valid(l)`, beside the feature. Only the server makes licenses with editions, so with offline only, say so and offer the server |
| Encrypt | Step 8 |

## 3. Install the seller's tool

<!-- x-release-please-start-version -->
```sh
(f=$(mktemp) && curl -fsSL https://github.com/realjesset/blood-license/raw/v0.2.0/tools/install.sh -o "$f" && sh "$f"; rm -f "$f")
export PATH="$HOME/.local/bin:$HOME/.blood/bin:$PATH"
```
<!-- x-release-please-end -->

## 4. Make the keys

**If a license server already has this app as a product, skip this step, the `export` in step 5 and the import in step 7.** Ask the user for the trust file from the product's page there, with the app's namespace, and use it as `trust.blood`.

If `BLOOD_LICENSE_DIR` is set, someone is trying things out. **Ask** before going on, unless the user has said that it's meant, because the keys would go there and not where they are kept for good.

```sh
blood-license "APP NAME" init
```

It prints the folder that holds the secret keys. It never replaces keys that exist. **Never read, print, copy or commit that folder.**

## 5. Add the package

In the app's folder:

<!-- x-release-please-start-version -->
```sh
blood pkg add github:realjesset/blood-license@v0.2.0 --path license --name license --caps .Clock --caps .Fs --allow-ffi
blood pkg lock
blood-license "APP NAME" export trust.blood NAMESPACE
```
<!-- x-release-please-end -->

`NAMESPACE` is the one that the app's entry file declares. Put `trust.blood` beside that file and commit it. It holds nothing secret.

If the app's `package.blood` lists `caps`, it needs `.Clock`, `.Env`, `.Fs`, `.Net`, `.Process` and `.Stdio` there, because the app provides `std.sys.Host`.

## 6. Ask for a license in the app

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

If the user chose that only some features need a license, put the check in front of those instead of the start, and a way to the license screen in the app.

Then wrap `main`, keeping everything the app already provides:

```blood
provide { std.sys.Host, license.Security } { provide { license.Crypto.System } {
    // what main did before
} }
```

**A command-line app** checks before it does anything else. Add `--license TEXT` for entering one, which says `state.message()` also when it worked. Add `--new-license-code`, which prints `desk.new_mac_code()?` and says that the license from before no longer works. Do both in the way the app handles its other options:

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
- Check beside the paid work too, with its own call of `desk.check()`, and not only in one function that a single change could switch off.
- Never lock people out of their own files. Opening and exporting what they made keeps working after a license has ended.

## 7. License keys (online or both)

<!-- x-release-please-start-version -->
```sh
blood pkg add github:realjesset/blood-license@v0.2.0 --path online --name license.online --caps .Clock --caps .Fs --caps .Process --allow-ffi
blood pkg lock
```
<!-- x-release-please-end -->

Add to `licensed.blood`, with the address of the server and the product's id. The id is the last part of the address of the product's page. Importing the keys prints it too. Usually it is the app's name in small letters with `-` between words, such as `blood-record`, so use that until the server is there:

```blood
const LICENSE_SERVER: license.online.Server = license.online.Server { address: "https://licenses.example.com", product: "PRODUCT ID" }
```

This is the part that differs from step 6. In an app with a window, `message` goes on the license screen instead:

```blood
/// Takes a license key, or a license that was made by hand. The sentence is for the user.
fn enter_license(text: str, label: str) -> (bool, str) needs { license.Crypto, std.sys.Clock, std.sys.Env, std.sys.Fs, std.sys.Process } fails { license.CryptoFailed, std.sys.IoError } {
    let desk = license_desk()
    let state = if text.trim().starts_with("LIC1") { license.online.install(desk, text)? } else {
        match license.online.activate(desk, LICENSE_SERVER, text, label)? {
            .Answered { state } => state
            .Refused { message, .. } => return (false, message)
            .Unreachable => return (false, "The license server can't be reached. Try again later.")
        }
    }
    (state is .Valid(_), state.message())
}

/// At the start, and once a day in an app that stays open. Asks the server if it is nearly time.
/// Returns why it said no, for the user, if the app can't go on without it.
fn check_in(label: str) -> str needs { license.Crypto, std.sys.Clock, std.sys.Env, std.sys.Fs, std.sys.Process } {
    let desk = license_desk()
    let answer: Option<Option<license.online.Outcome>> = try license.online.check_in(desk, LICENSE_SERVER, label)
    if desk.check() is .Valid(_) { return "" }
    if answer is .Some(.Some(.Refused { message, .. })) { message } else { "" }
}

/// Whether what is paid for may run. `edition` is empty if any license will do. Never uses the network.
fn may_run(edition: str) -> bool needs { license.Crypto, std.sys.Clock, std.sys.Env, std.sys.Fs } {
    if license_desk().check() is .Valid(l) { edition.is_empty() || l.has(edition) } else { false }
}
```

- When the user can't go on, show what `check_in` returned, or `state.message()` if that is empty.
- `label` is what the seller sees, such as the name of the Mac from `std.sys.Env.hostname()`.
- `state.message()` for `.Missing` talks about sending a code. Say "Enter your license key" there instead.
- **In a command-line app,** ask for the key and read it from the input, as in `app --license-key`, rather than taking it as an argument. Arguments end up in the shell's history. Licenses that start with `LIC1` only work on one Mac and may be arguments.
- **Somewhere in the settings:** "Stop using this license on this Mac", which calls `license.online.deactivate(desk, LICENSE_SERVER)?` after asking.
- **Whatever these return, `desk.check()` decides.** Without the internet the app goes on until the days are over.
- They wait for the network for up to ten seconds, so never call them while drawing. Use the app's own way of doing slow work.
- For "both", keep the Mac code on the license screen, under "This Mac can't go online".

**The server.** Follow [the hosting guide](https://github.com/realjesset/blood-license/blob/main/docs/host-the-server.md) for what the user chose. You may prepare the files, but let the user run what needs their server, their domain or their password. If they decide later, use `http://127.0.0.1:4180` from a constant that is easy to find, and tell them that it has to be changed before a release.

A new server needs the same keys as the app, so the user imports the folder from step 4 into it: [Moving from the tool on your Mac](https://github.com/realjesset/blood-license/blob/main/docs/host-the-server.md#everyday-things). From then on they make licenses on the server's page only, and take `trust.blood` for each release from there.

How long the app may go without the internet, the number of Macs, the last day and editions are chosen for each license on that page, not in the app. For a shop, give the user this call with their choices filled in. The token is made on the server's settings page. It belongs on the shop's server and **never in the app**:

```sh
curl https://licenses.example.com/v1/licenses -H "Authorization: Bearer $TOKEN" -H "Content-Type: application/json" \
  -d '{"product": "PRODUCT ID", "name": "CUSTOMER", "email": "EMAIL", "last_day": "2027-12-31", "max_devices": 1, "check_in_days": 30, "features": ["pro"], "reference": "ORDER NUMBER"}'
```

The answer has the `key` for the customer. A trial has a `last_day` two weeks from now, say. Leave `last_day` empty for forever, `check_in_days` at 0 for never, and `features` empty without editions. The `reference` makes sure that a sale which is reported twice gives one license. Use these names exactly, because others are ignored.

## 8. Protect it (if the user wants more than a check)

Encryption is what works: what a license has to open isn't in the app for someone without one. Don't mangle names or strings by hand, and don't write any encryption yourself. That makes the code worse and stops nobody.

1. **Data.** Move what the app can't work without, such as tables, templates, prompts or presets, out of the source into a file. Read it with `desk.unlock_data(path)?` **before the work that needs it begins,** and keep it in memory until that work is done. It fails once the license has ended, and work that is running has to be able to finish. Never write or log it.
2. **Programs** that the app starts itself: `desk.unlock_programs(folder, ["name"])?`. Read [how to clean up after them](https://github.com/realjesset/blood-license/blob/main/docs/add-to-your-app.md#4-lock-your-programs-optional) first.
   An edition such as Pro isn't encrypted on its own: any license of the app opens what is locked.
3. **Where it goes:** `Contents/Resources` in an app bundle. For a command-line app, beside the program. Find it from the real path of the program: `std.os.argv0_bytes()`, through `std.sys.which` if there is no `/` in it, and then `std.sys.Fs.resolve`. Never look in the folder the user is in.
4. In the app's release script, or a new `release.sh` if there is none, in this order. **Signing has to come after `strip`,** or macOS ends the program without a word:

   ```sh
   blood build --release -o "$OUT/NAME"
   strip -x "$OUT/NAME"                      # function names show where the checks are
   # programs that will be locked: strip and sign them now, before locking
   blood-license lock path/to/trust.blood FILE "$OUT/FILE.locked"
   codesign --force --sign "${SIGN_IDENTITY:--}" "$OUT/NAME"   # last, and the whole bundle if there is one
   ```

5. **The unlocked file must not be in the release,** nor its content in the program. Check both: `strings - PROGRAM | grep "something from the file"` finds nothing.
6. For development, read the plain file only when there is no locked one, and only if the app's `package.blood` lies beside it. A release has neither. Ask `desk.check()` before that too, so that removing the locked file doesn't get anyone further, and never put a path of the user's own computer into the program.

If nothing in the app suits, say so and stay with the check. Don't lock what free features need, or what customers need to open and export their own files.

## 9. Prove it

Run the built app with a throwaway home, so that the user's own data stays as it is. Set it for the app alone, `HOME=$(mktemp -d) path/to/app`, because `blood` keeps its packages in the home folder:

1. `blood check`, `blood lint` and `blood test` pass as before.
2. Build it. Run it without a license: it shows the code and doesn't start.
3. Run it with `--license nonsense`: it says the license isn't complete. With license keys, use `LIC1nonsense` for this, because anything else is taken for a key.
4. With paid features only: what is free works without a license, and what is paid doesn't.
5. With something encrypted: build a release, and see that the content isn't in the app and that the feature refuses to work without a license.
6. With license keys: enter `AAAAA-BBBBB-CCCCC-DDDDD-EEEEE`. It says that the key isn't right, or without a server that it can't be reached, and never crashes.
7. Leave the last step to the user, because it uses their keys: start the app **normally**, run `blood-license "APP NAME"`, paste the code the app shows on the page that opens, and enter the license in the app. With a server, they make a license on its page and enter the key. The codes from your throwaway home are worthless.

## 10. Write down the choices

Put a short `LICENSING.md` beside the app's README, or a section in it if that is where such things are: what the user chose in step 2, how to make a license with those choices, and what to do for each release. No keys, tokens or passwords. The next person or agent starts from it.

## 11. Tell the user

- What you changed, and what you saw in step 9.
- To back up the folder from step 4, and with a server its database. **If it is lost, they can't make licenses for this app again.**
- Offline: to run `blood-license "APP NAME"` to make licenses, and `blood-license "APP NAME" export …` before each release, so that revoked Macs are refused by it.
- Offline: that a license can't be revoked on a Mac before its last day unless the app is updated, so an end date is wise. Online: that suspending works once the days without the internet are over, and never for licenses made by hand.
- **That no protection is perfect.** What is encrypted is useless without a license, but someone who has one can still copy what it opens. [What it can't stop](https://github.com/realjesset/blood-license/blob/main/docs/security.md#what-it-cant-stop) says it plainly. Never promise that the app can't be cracked.
