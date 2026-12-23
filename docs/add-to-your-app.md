# Add it to your app

[`example/main.blood`](../example/main.blood) is a complete app that does steps 1 to 3.

## 1. Depend on it

In your app's folder:

<!-- x-release-please-start-version -->
```sh
blood pkg add github:realjesset/blood-license@v0.1.0 --path license --name license --caps .Clock --caps .Fs --allow-ffi
blood pkg lock
```
<!-- x-release-please-end -->

`--allow-ffi` is needed because the package calls Apple's Security framework. If your `package.blood` lists `caps`, it needs `.Clock` and `.Fs`, and what `std.sys.Host` provides: `.Env`, `.Net`, `.Process` and `.Stdio`.

## 2. Say whose licenses you accept

```sh
blood-license "Your App" init      # once, makes your keys
blood-license "Your App" export path/to/trust.blood your_namespace
```

This writes your public key and the list of revoked Macs. Commit the file. Run the command again for each release, so that Macs you revoked are refused by it.

## 3. Check the license

```blood
provide { std.sys.Host, license.Security } { provide { license.Crypto.System } {
    let desk = license.Desk.new(data_dir, license.Trust.new(LICENSE_KEY, REVOKED))
    let code: Option<str> = try desk.mac_code()  // makes this Mac's key the first time
    let state = desk.check()
} }
```

`data_dir` is your app's own folder in `~/Library/Application Support`. The Mac's key is kept there, so keep the folder when your app is updated. Each user account on a Mac has its own, and needs its own license.

| Call | What it does |
| --- | --- |
| `desk.mac_code()` | The code to show the user. Makes this Mac's key the first time, so call it before `check`. Fails when that key can't be used |
| `desk.new_mac_code()` | A new key and code, when the user asks for one. Ends the license they have |
| `desk.install(text)` | Keeps a license if it is valid. If not, the old one stays |
| `desk.check()` | Whether the app may run now |

`check` and `install` return a `license.State`. `state.message()` is a sentence for the user in English, or write your own:

| State | Tell the user |
| --- | --- |
| `.Valid(license)` | Nothing. `license.name` and `license.last_day` are there to show |
| `.Missing` | Send us this code to get a license |
| `.Unreadable` | Copy the whole license |
| `.OtherMac` | This license is for another Mac. Here is this Mac's code |
| `.Expired(day)` | It ended after `license.day_text(day)` |
| `.Revoked` | It is no longer accepted |
| `.KeyUnusable` | Restart the Mac. If that doesn't help, make a new code with `desk.new_mac_code()` and ask for a new license |

`.KeyUnusable` can pass by itself, so give someone who was licensed a moment ago an hour before you stop new work because of it. **Only call `new_mac_code` when the user asks for it:** it ends the license they have.

A license ends at noon UTC on the day after its last day, when that day is over everywhere.

Check when the app starts, before the work you charge for, and every few minutes in between. A check takes a few milliseconds and never uses the network. **Let work that is already running finish.** Nobody should lose something because a license ended halfway.

## 4. Lock your programs (optional)

A check inside a program can be patched out. A program that is encrypted can't even be started without a license. This works for programs that your app starts, not for the one the user opens.

When you build, after signing the program:

```sh
blood-license lock path/to/trust.blood build/worker "Your.app/Contents/Resources/worker.locked"
```

This needs only `trust.blood` and none of your secrets, so a build server can do it.

Put locked programs in `Resources`. `codesign` refuses files in `MacOS` that aren't programs.

In your app, just before starting it:

```blood
let folder = desk.unlock_programs(resources, ["worker"])? ?? own_folder
```

It returns `.None` when there is no locked program, as in a build for development. If the program can't be started, call `desk.remove_programs(folder)`.

A license that has ended still unlocks, so that a program can look after the user's files, such as repairing one after a crash. A revoked one doesn't. Whether the program may do its real work is up to `check`. In the program itself:

```blood
desk.tidy_programs(own_folder)          // removes what a crash left behind
defer desk.remove_programs(own_folder)  // removes itself at the end
```

All programs you unlock together share a folder that goes when the first of them calls `remove_programs`, so only let the one that outlives the others do it. Only one copy may run at a time, so take a lock file first. The program should call `desk.check()` too: a copy of it taken to another Mac then refuses to run.

## 5. Lock data (optional)

The strongest protection for an app that is a single program. Take something it can't do its work without, such as tables, templates, prompts or presets, out of the source and into a file, and lock that:

```sh
blood-license lock path/to/trust.blood presets.json "Your.app/Contents/Resources/presets.locked"
```

```blood
let presets = desk.unlock_data(std.path.join(resources, "presets.locked"))?
```

It is opened in memory only, and needs a license that is valid now. Taking the checks out of the app doesn't bring the data back. Load it before the work that needs it, and keep it in memory until that is done, because it can't be opened any more once the license has ended. Never write it to a file or a log.

Don't lock what a customer needs to open their own files after a license has ended.

## 6. Leave no signs for a cracker

Release builds hold the names of functions, which show where to look. Take them out before signing:

```sh
strip -x "Your.app/Contents/MacOS/your-app"
codesign --force --sign "$IDENTITY" --options runtime "Your.app"
```

Check in more than one place, near the work that is paid for, and not only in one function that a single change could switch off. This makes cracking slower. Only locking makes something missing.

## Checklist for a release

- [ ] `blood-license … export` was run for this release
- [ ] Names were stripped, before signing
- [ ] Programs were signed before they were locked
- [ ] No locked file is also in the app unlocked
- [ ] The app was started once on a Mac without a license, and once with one
