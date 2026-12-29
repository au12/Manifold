# Installing

The quickest way to use Manifold is to [open it in your browser](https://au12.github.io/Manifold/). There is nothing to install. The page is updated with each release, and after the first visit it works offline. The app sends nothing anywhere: your builds and settings stay in your browser.

This page covers the other ways: [on a phone's home screen](#phones), [Windows](#windows), [Mac](#mac), and your own server with [Unraid](#unraid) or [Docker](#docker).

## Unraid

Until it is in Community Applications, add the template by hand. In a terminal on the server:

```sh
wget -P /boot/config/plugins/dockerMan/templates-user https://raw.githubusercontent.com/au12/Manifold/main/unraid/manifold.xml
```

Then Docker, Add Container, and pick Manifold. The page is at `http://your-server:18436`.

## Docker

```sh
docker run -d --name manifold -p 18436:18436 --read-only --cap-drop ALL --restart unless-stopped ghcr.io/au12/manifold:latest
```

There is a [docker-compose.yml](../docker-compose.yml) too. The container keeps no data, so there is no volume and there are no settings.

## https

**Use https.** Browsers only allow the fast sound path, installing and offline use on https. On plain http it still plays, with pedals about 50 ms later. In Nginx Proxy Manager, point a host at port 18436 and turn on SSL; WebSockets are not needed.

Browsers keep three things for https (and `localhost`): the sound path with the least delay, installing, and offline use. On `http://your-server:18436` it plays through a slower path and says so in Settings.

**Nginx Proxy Manager:** add a proxy host, scheme `http`, forward to your server's address and port 18436, then request a certificate on the SSL tab and turn on Force SSL. WebSockets and Cache Assets can stay off. The app sets its own cache and security headers.

It has no sign-in because there is nothing in it to protect: it serves the same files to everyone and accepts nothing.

## Phones

There are [native apps for Android, iPhone and iPad](phones.md). This is the other way: the web app, on the home screen.

1. Open [au12.github.io/Manifold](https://au12.github.io/Manifold/), or your own server's https address.
2. **iPhone and iPad:** in Safari, Share, then Add to Home Screen. **Android:** in Chrome, the menu, then Install app or Add to Home screen.
3. Open it once from the icon while connected. Settings, Install and offline says when it is saved.

Updates arrive by themselves: the new version loads in the background and Settings offers a restart.

## Settings of the container

None are needed. `PORT` changes the port inside the container from 18436. It runs as 99:100, needs no volume, and works with a read-only file system.

## Windows

[Manifold-Setup.exe](https://github.com/au12/Manifold/releases/latest/download/Manifold-Setup.exe) installs for your user, without administrator rights. It uses the WebView2 that Windows 10 and 11 already have, and fetches it if it is missing. Remove it from Settings, Apps. If you have version 2.0.0, called Firing Order, remove that there too: Windows treats it as a separate app.

## Mac

[Manifold.pkg](https://github.com/au12/Manifold/releases/latest/download/Manifold.pkg) puts Manifold in Applications. It needs macOS 13 or later, on Apple Silicon or Intel. To do it from the terminal instead: `curl -fsSL https://raw.githubusercontent.com/au12/Manifold/main/get.sh | bash`. If the release notes say it is not notarized, open it the first time from System Settings, Privacy & Security, Open Anyway. It replaces version 2.0.0, which was called Firing Order. To remove it, drag it to the Trash, or run `apps/mac/uninstall.sh`.
