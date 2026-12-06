# AI agents (MCP)

The clock is a Model Context Protocol server at `http://<name>.local/mcp` (Streamable HTTP, plain JSON replies). Agents can read its status and control timers, alarms, radio and playback.

## Connect

1. Web Settings → **Agent access**: switch it on and tap Copy.
2. Add the server to your client.

**Copilot CLI:** run `/mcp add` and enter type `http`, URL `http://neonclock.local/mcp`, header `Authorization: Bearer <token>`. Or edit `~/.copilot/mcp-config.json`:

```json
{
  "mcpServers": {
    "neon-clock": {
      "type": "http",
      "url": "http://neonclock.local/mcp",
      "headers": { "Authorization": "Bearer <token>" },
      "tools": ["*"]
    }
  }
}
```

**VS Code**, `.vscode/mcp.json` (prompts for the token once):

```json
{
  "inputs": [{ "type": "promptString", "id": "neon-token", "description": "Neon Clock agent token", "password": true }],
  "servers": {
    "neon-clock": {
      "type": "http",
      "url": "http://neonclock.local/mcp",
      "headers": { "Authorization": "Bearer ${input:neon-token}" }
    }
  }
}
```

**Claude Desktop**, through the `mcp-remote` bridge:

```json
{
  "mcpServers": {
    "neon-clock": {
      "command": "npx",
      "args": ["mcp-remote", "http://neonclock.local/mcp", "--allow-http", "--header", "Authorization:${AUTH}"],
      "env": { "AUTH": "Bearer <token>" }
    }
  }
}
```

For several clocks, add one server per name (`http://bedroom.local/mcp`, …).

## Tools

| Tool | Arguments | Does |
|---|---|---|
| `get_status` | | Time, what's ringing, timer, audio, volume, next alarm, weather |
| `get_weather` | | Temperature, high/low, conditions, units, age |
| `set_timer` | `minutes` 0–99, `seconds` 0–5999 (total 10 s–99:59) | Starts or replaces the timer |
| `pause_timer` | `resume` (bool) | Pauses, or resumes with `resume: true` |
| `cancel_timer` | | Cancels a running or paused timer |
| `list_stations` | | Saved stations with index |
| `play_radio` | `station`: name, part of it, or index | Fuzzy match; refuses text that matches nothing |
| `stop_audio` | | Stops radio, URL or cast (use this as mute) |
| `set_volume` | `level` 1–10 | |
| `list_alarms` | | Index, time, days, enabled, sound, gentle |
| `set_alarm` | `time` HH:MM, `days` (`daily`, `weekdays`, `weekends`, `once`, or `mon,wed,fri`), `sound` (Beep, Chime, Rising, Custom or a station name), `gentle` (bool), `index` to update | Creates or updates and enables |
| `enable_alarm` | `index`, `enabled` (bool) | |
| `delete_alarm` | `index` | |
| `snooze` | | Snoozes the ringing alarm 9 min |
| `stop_alarm` | | Stops the ringing alarm or timer |
| `play_url` | `url` http(s), `title` | Plays a stream or file |
| `reboot` | | Restarts the clock (back in about 20 s) |

Errors come back as tool results with `isError: true` and a sentence the agent can act on (for example "No station matches 'jazz'. Use list_stations.").

## Example prompts

- "What's the clock doing?"
- "Set a 12 minute timer." / "Pause the timer."
- "Wake me at 6:45 on weekdays with gentle wake-up and the synthwave station."
- "Play Virgin Rock 80 at volume 4." / "Stop the music."
- "What's the weather like outside?"

Anyone with the token can control the clock. Regenerate it in Settings to revoke all agents at once.
