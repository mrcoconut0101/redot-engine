# Redot Cyber VR Edition

Custom fork of **Redot Engine 26.4 beta** (Godot 4.5.2 base) tailored for a fast-paced neon sci-fi **VR + PC parkour shooter** targeting the **Epic Games Store**.

## What Was Added

### 1. Native C++ Modules

| Module | Singleton | Purpose |
| --- | --- | --- |
| `modules/discord_rpc/` | `DiscordRPC` | Zero-dependency Discord IPC Rich Presence client (Windows named pipes & Unix domain sockets), party invites, timestamps, buttons. |
| `modules/eos_bridge/` | `EOSBridge` | Unified Epic Online Services & EGS launcher arg parser (`-AUTH_*`, `-epic*`). Auto-detects `IEOS` (`epic-online-services-godot`), native EOS SDK DLL, or built-in Dev Mock mode. |
| `modules/easy_multiplayer/` | `EasyMultiplayer` | One-call `quick_host()` / `quick_join()` wrapper over `ENet`, `EOSGMultiplayerPeer`, or custom `MultiplayerPeer` with room codes, VR/PC player profiles, and auto-sync to `EOSBridge` + `DiscordRPC`. |
| `modules/mcp/` (upgraded) | `MCPHttpServer` | Adds a non-blocking live localhost HTTP MCP server (`http://127.0.0.1:6570/mcp`), new `editor_action` tool (`get_status`, `get_open_scene_tree`, `get_selection`, `save_current_scene`, `rescan_filesystem`, `play_main_scene`, `stop_playing`, `capture_editor_viewport`), and live runtime bridge actions (`set_property`, `call_method`, `get_perf_metrics`). |
| `modules/cyber_suite/` (editor-only) | — | Adds the **Cyber Suite** `EditorDock` with **MCP AI**, **EOS / EGS**, **Discord**, and **MP & VR** tabs. |

### 2. Enhanced Editor Theme
- Built-in **"Cyber Neon"** preset registered in `editor/themes/editor_theme_manager.cpp` and `editor/settings/editor_settings.cpp`.
- One-click activation from **Cyber Suite → MP & VR → Apply Cyber Neon Editor Theme**.

### 3. In-Game VR + PC Kit (`templates/cyber_vr_kit/`)
- Neon glass panel, radial speed lines, and reactive grapple reticle shaders.
- Ready-to-use `cyber_neon_theme.tres`.
- `VRCurvedPanel3D` diegetic VR UI panel with laser-pointer input & PC fallback.
- `MultiplayerLobbyHUD` wired to `EasyMultiplayer`, `EOSBridge`, and `DiscordRPC`.
- `DualModeParkourRig` unified OpenXR + PC FPS grappling parkour scaffold with RPC pose sync.

## Live MCP AI Setup

1. Open the **Cyber Suite → MCP AI** tab in the editor.
2. Click **Start HTTP MCP Server** (default port `6570`).
3. Click **Copy MCP JSON** and paste into your AI client config:

```json
{
  "mcpServers": {
    "redot-cyber-vr": {
      "type": "http",
      "url": "http://127.0.0.1:6570/mcp"
    }
  }
}
```

Headless stdio mode (`--mcp-server`) remains 100% intact.

## Windows Builds (GitHub Actions CI)
- Workflow: [`.github/workflows/cyber_vr_build.yml`](.github/workflows/cyber_vr_build.yml)
- Artifacts:
  - `redot-cyber-vr-windows-editor` — compiled `redot.windows.editor.x86_64.exe` + `templates/cyber_vr_kit/`
  - `redot-cyber-vr-windows-template-release` — Windows export template (built on tags or manual dispatch with `build_export_template: true`)

## Production EOS Setup (Epic Games Store)
1. Create your Product, Sandbox, Deployment, and Client in the [Epic Developer Portal](https://dev.epicgames.com/portal).
2. Enter IDs in **Cyber Suite → EOS / EGS** and click **Save EOS Settings**.
3. For real EOS P2P relay and EGS overlay/achievements, install [`3ddelano/epic-online-services-godot`](https://github.com/3ddelano/epic-online-services-godot) as a GDExtension in your game project — `EOSBridge` and `EasyMultiplayer` automatically switch from Dev Mock to EOSG when `IEOS` / `EOSGMultiplayerPeer` are detected.
