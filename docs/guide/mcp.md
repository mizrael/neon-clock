# AI agents (MCP)

The clock is a Model Context Protocol server at `https://<name>.local/mcp` (Streamable HTTP over TLS, plain JSON replies). Agents can read its status and control timers, alarms, radio and playback. Plain `http://` is refused, so the token never crosses the network unencrypted.

## Connect

1. Web Settings → **Agent access**: tap the key to open `https://<name>.local/agent`. Check the browser certificate's SHA-256 prefix against the clock's **Settings → TLS** row before proceeding. If it matches, tap the lock on that row and enter the six-digit code on the HTTPS page within 60 seconds. Copy the token. The phone PIN does not work here.
2. Save the clock's certificate and check it against the clock's Settings screen (the **TLS** row shows the first 8 hex digits):

   ```sh
   openssl s_client -connect neonclock.local:443 </dev/null 2>/dev/null | openssl x509 > ~/neonclock.pem
   openssl x509 -in ~/neonclock.pem -noout -fingerprint -sha256
   ```

3. Add the server to your client and make it trust `~/neonclock.pem`. Node-based clients (Copilot CLI, VS Code, `mcp-remote`) read `NODE_EXTRA_CA_CERTS`; start them with `NODE_EXTRA_CA_CERTS=~/neonclock.pem`. The certificate names `<name>.local`, so use that host, not the IP.

**Copilot CLI:** run `/mcp add` and enter type `http`, URL `https://neonclock.local/mcp`, header `Authorization: Bearer <token>`. Or edit `~/.copilot/mcp-config.json`:

```json
{
  "mcpServers": {
    "neon-clock": {
      "type": "http",
      "url": "https://neonclock.local/mcp",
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
      "url": "https://neonclock.local/mcp",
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
      "args": ["mcp-remote", "https://neonclock.local/mcp", "--header", "Authorization:${AUTH}"],
      "env": { "AUTH": "Bearer <token>", "NODE_EXTRA_CA_CERTS": "/Users/<you>/neonclock.pem" }
    }
  }
}
```

For several clocks, add one server and one certificate per name (`https://bedroom.local/mcp`, …). After renaming a clock, regenerate its certificate (Settings → TLS, tap the regenerate button twice), verify it and save it again.

## Tools

| Tool | Arguments | Does |
|---|---|---|
| `get_status` | | Time, what's ringing, timer, audio, volume, next alarm, weather, firmware version and build hash |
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

Anyone with the token can control the clock. Revoke access in web Settings to invalidate the token for all agents. Pairing again without revoking returns the same token.

One agent connection is served at a time; a new one closes the previous one. The first request on a connection pays the TLS handshake; keep the connection open for repeated calls.
