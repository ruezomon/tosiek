# Tosiek

Tosiek is a personal Discord assistant for Home Assistant. It is intended to run on your home server.

## Configuration

Create `config.json` in the repository root. The file is gitignored, so you can keep both tokens there without committing them.

```json
{
    "token": "YOUR_DISCORD_BOT_TOKEN",
    "home-guild": "YOUR_HOME_GUILD_ID",
    "whitelist": [
        "YOUR_DISCORD_USER_ID"
    ],
    "home-assistant": {
        "url": "http://127.0.0.1:8123",
        "plug-entity": "switch.room_plug",
        "token": "YOUR_HOME_ASSISTANT_TOKEN"
    }
}
```

- `token` is the Discord bot token.
- `home-assistant.token` is a long-lived Home Assistant access token, created in your Home Assistant user profile under **Security → Long-lived access tokens**.
- `home-assistant.plug-entity` must be the exact switch entity ID you want Tosiek to control.
- `home-guild` accepts either a string or an integer Discord ID. Whitelist entries must be string Discord user IDs. Only whitelisted users can execute commands.

Environment variables remain available as optional overrides. Non-empty values take precedence over the corresponding config values:

```sh
export TOSIEK_BOT_TOKEN="YOUR_DISCORD_BOT_TOKEN"
export TOSIEK_HA_TOKEN="YOUR_HOME_ASSISTANT_TOKEN"
```

The `home-assistant` section is optional. If it is omitted, the plug commands report that integration is not configured.

## Build and run

Compilation and launching are supported in the provided Docker development container. From the repository root inside that container:

```sh
cmake -S . -B bin
cmake --build bin
```

Run from the repository root:

```sh
./bin/tosiek
```

The default config path is `config.json` in the current working directory. For compatibility with earlier launches from `bin`, `../config.json` is used as a fallback. You can select another file explicitly:

```sh
./bin/tosiek --config /path/to/config.json
```

## Commands

- `/ping` — check whether the bot is active and running.
- `/ip` — get the public IP of the host server asynchronously.
- `/on` — turn on the configured Home Assistant switch.
- `/off` — turn off the configured Home Assistant switch.
- `/toggle` — toggle the configured Home Assistant switch.

Plug commands defer the Discord response, call Home Assistant asynchronously, and then read the resulting switch state before reporting it.
