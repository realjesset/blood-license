# Make, renew and revoke licenses

```sh
blood-license "Your App"
```

This opens a page that only your own computer can reach. Stop it with Control-C when you're done. The address holds a new secret each time, so a bookmark won't work.

- **Create:** enter who it is for, their Mac code and the last day. Leave the day empty for a license that never ends.
- **Renew:** choose a new last day and send the new license. The old one keeps working until its own last day.
- **Revoke:** you can't make new licenses for that Mac code, and your next release won't accept any it has. Another user account on the same Mac, or a new code, counts as another Mac.

## Back up your keys

Everything is in `~/Library/Application Support/Blood License/Your App`:

| File | What it is |
| --- | --- |
| `keys.json` | Your secret keys. **Anyone who has it can make licenses and open your locked programs** |
| `licenses.json` | Every license you made |

**Back up the whole folder, again after making licenses,** somewhere safe and offline, and never in Git. Without `keys.json` you can't make licenses for the app that customers already have. Without `licenses.json` nobody knows who was revoked.

## Revoking has a limit

A license works offline, so nothing tells a customer's Mac that you revoked it. The version they have keeps working until the license's last day. Prefer a year over "never ends": the last day is what really stops a license.

## When a customer writes

| They say | Do this |
| --- | --- |
| "I have a new Mac" | Make a license for the new code. Revoke the old one if they gave the Mac away |
| "It says it ended", but the last day is still to come | Their clock was once past that day. They correct their clock, and you renew the license, which starts from your clock |
| "It says it ended", and a renewal says so too | Several clocks were wrong at once. They make a new code in the app, and you make a license for it |
| "The key can't be used" | Restart the Mac. If it stays, they moved to a new Mac or the file was damaged. They make a new code in the app, and you make a license for it |
| "It's for another Mac", on the same Mac | The app's folder was deleted, and the key with it. Make a license for the new code |
| "I moved to a new user account" | Each account has its own code |
