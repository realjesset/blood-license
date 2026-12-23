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
   git clone --branch v0.2.0 https://github.com/realjesset/blood-license.git
   cd blood-license/deploy
   echo "DOMAIN=licenses.example.com" > .env
   docker compose up -d
   docker compose logs server
   ```

   The first build takes a few minutes. The log shows the password for the web page, **this once**.
3. Open `https://licenses.example.com` and log in. Caddy gets the certificate by itself.

To update, check out the new version and run `docker compose up -d --build`.

## On a Linux server without Docker

You need glibc 2.36 or newer, such as Debian 12 or Ubuntu 24.04.

1. Build it, on this machine or one like it:

   ```sh
   sudo apt install clang curl git libssl-dev
   curl -fsSLO https://github.com/anomalyco/blood/raw/v0.0.20/tools/install/install.sh && sh install.sh --version 0.0.20
   export PATH="$HOME/.blood/bin:$PATH"
   git clone --branch v0.2.0 https://github.com/realjesset/blood-license.git && cd blood-license
   blood pkg fetch && blood build server.main -o build/blood-license-server
   ```

   Set `BLOOD_CPU=generic` before building if it will run on an older processor than the one you build on.
2. Install it as a service:

   ```sh
   sudo install build/blood-license-server /usr/local/bin/
   sudo install -m 644 deploy/blood-license-server.service /etc/systemd/system/
   echo "BLOOD_LICENSE_ADDRESS=https://licenses.example.com" | sudo tee /etc/blood-license.env
   sudo systemctl enable --now blood-license-server
   sudo journalctl -u blood-license-server
   ```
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

The disk has to belong to user 10001, or the server says that it can't open its folder.

## On your own Mac

```sh
brew install openssl
blood build server.main -o build/blood-license-server
mkdir -m 700 /tmp/licenses
BLOOD_LICENSE_DATA=/tmp/licenses build/blood-license-server serve
```

## Settings

| Variable | Default | |
| --- | --- | --- |
| `BLOOD_LICENSE_ADDRESS` | `http://` and where it listens | Where people reach it. With `https://`, browsers only send the login over HTTPS |
| `BLOOD_LICENSE_DATA` | `/var/lib/blood-license` | The folder of the database |
| `BLOOD_LICENSE_LISTEN` | `127.0.0.1:4180` | Where it listens |

## Back it up

**The database holds your secret keys and every license. If you lose it, no app you shipped can be licensed again.** Whoever has a copy can make licenses, so keep backups private.

Stop the server before copying the folder, so that the copy is complete:

```sh
# Docker, from the deploy folder
docker compose stop server
docker compose cp server:/var/lib/blood-license ./backup-$(date +%F)
docker compose start server

# Linux service
sudo systemctl stop blood-license-server
sudo cp -a /var/lib/private/blood-license ./backup-$(date +%F)
sudo systemctl start blood-license-server
```

It is away for a second or two. Apps don't notice, because they only check in now and then. To restore, stop the server, put the folder back, and start it. Try that once before you need it.

## Everyday things

- **Lost the password?** `blood-license-server password` makes a new one and logs everyone out. With Docker: `docker compose exec server blood-license-server password`.
- **Moving from the tool on your Mac?** Copy the folder with your keys to the server, run `blood-license-server import "Your App" FOLDER`, and delete the copy. Apps you have shipped then accept licenses from the server.
- **Too many requests?** The server doesn't limit them itself. License keys and passwords are far too long to guess, but if someone floods it, limit requests in the proxy.
- **Privacy:** it stores what you type about customers, the name each Mac sends, and when it was last seen. It keeps no addresses, and sends nothing anywhere.
