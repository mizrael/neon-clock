# MCP

- `/mcp` is a Model Context Protocol server over Streamable HTTP without SSE, served only on HTTPS port 443 (see https.md); port 80 answers 403. Each JSON-RPC POST gets one `application/json` reply (allowed by the spec); notifications get 202; GET and DELETE get 405. No sessions, no batching. Protocol versions 2025-06-18, 2025-03-26 and 2024-11-05 are echoed; anything else gets 2025-06-18.
- Auth is the agent Bearer token only (the PIN cookie does not work here), and only while agent access is on. Any `Origin` header must be `neonclock.local`, the clock's IP or localhost (DNS-rebinding guard from the spec).
- Parsing uses ArduinoJson 7; `serializeJson(x, String&)` overwrites the string, so build pieces separately.
- `mcpHandle()` is transport-neutral (body, Authorization, Origin in; status, type, body out) and runs on the main loop.
- Tools are thin wrappers over the same `app*` hooks as the web API, so priority rules are shared. 17 tools; schemas live in `TOOLS` in `src/mcp.cpp`.
- `play_radio` matches by index, exact or substring name, or words: matched word characters must cover at least half of the query, so unrelated text is refused instead of playing a random station.
- `set_volume` takes 1-10 because the device has no level 0; `stop_audio` is the mute.
- Verified with the official TypeScript SDK client (`StreamableHTTPClientTransport`), v1.32.
