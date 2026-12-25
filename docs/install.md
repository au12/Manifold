# Installing

## https

Browsers keep three things for https (and `localhost`): the sound path with the least delay, installing, and offline use. On `http://your-server:18436` it plays through a slower path and says so in Settings.

**Nginx Proxy Manager:** add a proxy host, scheme `http`, forward to your server's address and port 18436, then request a certificate on the SSL tab and turn on Force SSL. WebSockets and Cache Assets can stay off. The app sets its own cache and security headers.

It has no sign-in because there is nothing in it to protect: it serves the same files to everyone and accepts nothing.

## Phones

There are [native apps for Android, iPhone and iPad](phones.md) that need no server. This is the other way: the web app from your own server, on the home screen.

1. Open your https address.
2. **iPhone and iPad:** in Safari, Share, then Add to Home Screen. **Android:** in Chrome, the menu, then Install app or Add to Home screen.
3. Open it once from the icon while connected. Settings, Install and offline says when it is saved.

Updates arrive by themselves: the new version loads in the background and Settings offers a restart.

## Settings of the container

None are needed. `PORT` changes the port inside the container from 18436. It runs as 99:100, needs no volume, and works with a read-only file system.

## Windows

[Manifold-Setup.exe](https://github.com/au12/Manifold/releases/latest/download/Manifold-Setup.exe) installs for your user, without administrator rights. It uses the WebView2 that Windows 10 and 11 already have, and fetches it if it is missing. Remove it from Settings, Apps. If you have version 2.0.0, called Firing Order, remove that there too: Windows treats it as a separate app.

## Mac

[Manifold.pkg](https://github.com/au12/Manifold/releases/latest/download/Manifold.pkg) puts Manifold in Applications. If the release notes say it is not notarized, open it the first time from System Settings, Privacy & Security, Open Anyway. It replaces version 2.0.0, which was called Firing Order. To remove it, drag it to the Trash, or run `apps/mac/uninstall.sh`.
