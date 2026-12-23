# Host the license server

You need this when customers should type a license key into your app, when a license should work on several Macs, or when you want to suspend one. If you only make a few licenses by hand, [the tool on your own Mac](make-licenses.md) is enough.

It is one program with one database file, and runs on Linux and macOS. It needs about 50 MB of memory, a name such as `licenses.example.com`, and HTTPS in front of it.

| Way | Good for |
| --- | --- |
| [Docker](#with-docker) | Any machine with Docker. HTTPS is included |
| [Without Docker](#on-a-linux-server-without-docker) | A small Linux server that you look after yourself |
| [A platform that runs containers](#on-a-platform-that-runs-containers) | Fly.io, Railway, Render and the like |
| [Your own Mac](#on-your-own-mac) | Trying it out |

## With Docker

1. Point the name at the machine: an `A` record for `licenses.example.com`. Open ports 80 and 443.
2. On the machine:

   ```sh
   git clone --branch v0.2.0 https://github.com/realjesset/blood-license.git # x-release-please-version
   cd blood-license/deploy
   echo "DOMAIN=licenses.example.com" > .env
   docker compose up -d
   docker compose exec server blood-license-server password
   ```

   The first build takes a few minutes. The last command makes the password for the web page and shows it, **this once**.
3. Open `https://licenses.example.com` and log in. Caddy gets the certificate by itself.

To update, check out the new version and run `docker compose up -d --build`.

## On a Linux server without Docker

You need glibc 2.36 or newer, such as Debian 12 or Ubuntu 24.04.

1. Build it, on this machine or one like it:

   ```sh
   sudo apt install clang curl git libssl-dev lld
   curl -fsSLO https://github.com/anomalyco/blood/raw/v0.0.20/tools/install/install.sh && sh install.sh --version 0.0.20
   export PATH="$HOME/.blood/bin:$PATH"
   git clone --branch v0.2.0 https://github.com/realjesset/blood-license.git # x-release-please-version
   cd blood-license
   blood pkg fetch && blood build server.main -o build/blood-license-server
   ```

   Set `BLOOD_CPU=generic` before building if it will run on an older processor than the one you build on.
2. Install it as a service:

   ```sh
   sudo install build/blood-license-server /usr/local/bin/
   sudo useradd --system --home-dir /var/lib/blood-license --shell /usr/sbin/nologin blood-license
   sudo install -m 644 deploy/blood-license-server.service /etc/systemd/system/
   echo "BLOOD_LICENSE_ADDRESS=https://licenses.example.com" | sudo tee /etc/blood-license.env
   sudo systemctl enable --now blood-license-server
   sudo -u blood-license blood-license-server password
   ```

   The last command shows the password for the web page, **this once**. If something is wrong, `sudo journalctl -u blood-license-server` says what.
3. Put HTTPS in front. With [Caddy](https://caddyserver.com/docs/install), this is the whole `/etc/caddy/Caddyfile`:

   ```
   licenses.example.com {
       reverse_proxy 127.0.0.1:4180
   }
   ```

## On a platform that runs containers

Use `deploy/Dockerfile`, and give it:

- port **4180**, with the platform's HTTPS in front
- a **permanent disk** at `/var/lib/blood-license`. Without one, every restart loses all licenses and keys
- `BLOOD_LICENSE_ADDRESS` with the public address
- **exactly one** instance. Two can't share the database
- `/health` as the health check

The container starts as root to take over the disk, and then runs as a user without rights. Don't set another user. For the password, run `blood-license-server password` in the platform's console.

When the platform updates it, the old one has to stop before the new one starts. The new one refuses to run until then.

## On your own Mac

```sh
brew install openssl
blood build server.main -o build/blood-license-server
mkdir -m 700 /tmp/licenses
export BLOOD_LICENSE_DATA=/tmp/licenses
build/blood-license-server password
build/blood-license-server serve
```

## Settings

| Variable | Default | |
| --- | --- | --- |
| `BLOOD_LICENSE_ADDRESS` | `http://` and where it listens | Where people reach it. With `https://`, browsers only send the login over HTTPS |
| `BLOOD_LICENSE_DATA` | `/var/lib/blood-license` | The folder of the database |
| `BLOOD_LICENSE_LISTEN` | `127.0.0.1:4180` | Where it listens |

## Back it up

**The database holds your secret keys and every license. If you lose it, no app you shipped can be licensed again.** Whoever has a copy can make licenses, so keep backups private.

Stop the server before copying the folder, so that the copy is complete. Keep the copy out of the `blood-license` folder:

```sh
# Docker, from the deploy folder
docker compose stop server
docker compose cp server:/var/lib/blood-license ~/blood-license-backup-$(date +%F-%H%M)
docker compose start server

# Linux service
sudo systemctl stop blood-license-server
sudo cp -a /var/lib/blood-license ~/blood-license-backup-$(date +%F-%H%M)
sudo systemctl start blood-license-server
```

It is away for a second or two. Apps don't notice, because they only check in now and then. To restore:

```sh
# Docker, from the deploy folder. It takes over the files when it starts.
docker compose stop server &&
  docker compose cp server:/var/lib/blood-license ~/blood-license-before &&
  docker compose run --rm --no-deps --entrypoint sh server -c 'rm -rf /var/lib/blood-license/*' &&
  docker compose cp ~/blood-license-backup-2027-01-31-0900/. server:/var/lib/blood-license &&
  docker compose start server

# Linux service
sudo systemctl stop blood-license-server &&
  sudo mv /var/lib/blood-license /var/lib/blood-license-before &&
  sudo cp -a ~/blood-license-backup-2027-01-31-0900 /var/lib/blood-license &&
  sudo chown -R blood-license:blood-license /var/lib/blood-license &&
  sudo systemctl start blood-license-server
```

Empty the folder first, as above: a file left from the newer database would damage the older one. Try all of it once before you need it. Macs that were activated after the backup have to enter their key again. A backup also brings back the password and API tokens of its time, so make a new password right away and remove the tokens you don't use. Delete what was there before once everything works.

## Everyday things

- **Lost the password?** Run the command that made it again. It logs everyone out. API tokens go on working, so if someone else got in, also remove those you don't know.
- **Moving from the tool on your Mac?** Copy the folder with your keys to the server, import it, and delete the copy. Apps you have shipped then accept licenses from the server, and Macs you revoked stay revoked. The server can't allow those again, so do that in the tool first.

  ```sh
  # Docker, from the deploy folder
  docker compose cp "Your App" server:/var/lib/blood-license/import
  docker compose exec server blood-license-server import "Your App" /var/lib/blood-license/import
  docker compose exec server rm -r /var/lib/blood-license/import

  # Linux service
  sudo cp -r "Your App" /var/lib/blood-license/import && sudo chown -R blood-license /var/lib/blood-license/import
  sudo -u blood-license blood-license-server import "Your App" /var/lib/blood-license/import
  sudo rm -r /var/lib/blood-license/import
  ```

- **Too many requests?** The server doesn't limit them itself. License keys and passwords are far too long to guess, but if someone floods it, limit requests in the proxy.
- **Privacy:** it stores what you type about customers, the name each Mac sends, and when it was last seen. It keeps no addresses, and sends nothing anywhere.
