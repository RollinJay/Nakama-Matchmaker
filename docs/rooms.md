# Friends' rooms

A room is a private server that one player opens on their own computer, for friends who have its code. It needs no other server. The launcher shares rooms with the mGBA, melonDS and IKEMEN GO forks, so a friend may also enter from the game itself. What a room is, what others in it can see, and how it works: [the IKEMEN GO fork's nakama/room/README.md](https://github.com/RollinJay/IkemenGo-Nakama/blob/main/nakama/room/README.md).

## In the launcher

1. Choose the game, then **Play with friends**.
2. To host, name the room, choose *Lobby* or *Temporary server*, then **Open the room**, and send the code to your friends.
3. To join, enter the code and press **Join**. Choose a game of the room's kind first, to play at once.

Both sides need the same game: for mGBA, the same profile, ROMs and saves; for DS games, the same ROM.

In a room the launcher signs in to the room's server with an account of that room alone, so whoever hosts it learns nothing about the player's account on other servers. It cannot be opened or left while a game runs.

Others in a room see a made-up IP address for you, a new one for every match. **Hide my IP address in rooms** is on unless you turn it off: everything then goes through other computers, so nobody can find your real address, but matches have more delay. With friends you trust, all turn it off to connect directly. A player whose side keeps a match from connecting directly gets a note that says why.

Hidden players go through a relay at Cloudflare that everyone shares, free up to a limit each month. A community that plays a lot can have its own, free: **Your community's own relay...** shows the steps (a Cloudflare account and one API token, which goes to Cloudflare alone). Its rooms, and the guests who come into them, then use it. Setting it up again asks whether to remove the old key that the relay no longer uses. The room window suggests it to a player who hosts a temporary server, until they press *Not now*, and to everyone once the shared relay is full.

## Building

The launcher starts the program `nakama-room`, which it looks for beside itself, then in `../libexec/` and `../Helpers/`. Build it from the IKEMEN GO fork (Go 1.27):

```
cd IkemenGo-Nakama/nakama/room
CGO_ENABLED=0 go build ./cmd/nakama-room
```

`cmake -DNAKAMA_ROOM=<path to nakama-room>` copies it beside the launcher and installs it. Without it the launcher works as before, and Play with friends says that the program is missing.

`launcher/Room.cpp`, `Room.h`, `RelayDialog.cpp` and `RelayDialog.h` are the same files as in the mGBA and melonDS forks' `netplay-servers`: change them together.
