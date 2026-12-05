# Stream Notify

OBS Studio plugin that posts to your Telegram channel when you go live and cleans up when the stream ends.

Stream Notify is a third-party plugin and is not affiliated with the OBS Project.

## Features

- Post to a Telegram channel when the stream starts, with an optional delay
- Post template with `{title}`, `{category}` and `{url}` from your Twitch channel
- "Watch stream" button under the post
- Attach an image or a snapshot of the current scene
- When the stream ends: edit the post, delete it or keep it
- Test post button to check the bot token and channel
- Bell button next to Start Streaming opens the settings
- Bot token and Twitch session are stored encrypted (Windows DPAPI)

## Requirements

- Windows 64-bit
- OBS Studio 32.2 or newer

## Install

1. Download `stream-notify-<version>-windows-x64.zip` from [Releases](https://github.com/yakovlef/obs-stream-notify/releases/latest)
2. Extract it into `C:\ProgramData\obs-studio\plugins`
3. Restart OBS

## Setup

1. Create a bot with [@BotFather](https://t.me/BotFather) and add it to your channel as an administrator
2. Click the bell next to Start Streaming
3. Enter the bot token and the channel (`@channel_name` or numeric chat ID)
4. Optionally connect Twitch to fill in the stream title and category
5. Click Send test post to check everything, then Save

## Build

Requires Visual Studio 2022 and CMake 3.28+. OBS sources and dependencies are downloaded on the first configure.

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release
```

## Release

Bump `version` in `buildspec.json`, merge to `main`, then push a matching tag:

```
git tag -a v0.1.0 -m "v0.1.0"
git push origin v0.1.0
```

The Release workflow builds the plugin and attaches the zip to a GitHub release.

## License

[GNU General Public License version 2 or later](LICENSE)
