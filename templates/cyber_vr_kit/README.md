# Cyber VR Starter Kit

Drop this folder into `res://addons/cyber_vr_kit` or `res://cyber_vr_kit` inside a **Redot Cyber VR Edition** project.

## Included
- `shaders/neon_glass_panel.gdshader` — Translucent obsidian panel with cyan/magenta edge glow & subtle scanlines.
- `shaders/speed_lines_hud.gdshader` — Momentum-driven radial speed lines (`speed_ratio` `0.0..1.0`).
- `shaders/grapple_reticle.gdshader` — Reactive lock-on grapple crosshair (`lock_strength`, `charge_ratio`).
- `ui/cyber_neon_theme.tres` — Ready-to-use neon sci-fi UI `Theme`.
- `ui/vr_curved_panel_3d.gd` — Diegetic 3D VR panel with `RayCast3D` laser-pointer input forwarding and automatic PC HUD fallback.
- `ui/multiplayer_lobby_hud.gd` — One-click lobby HUD connected to `EasyMultiplayer`, `EOSBridge`, and `DiscordRPC`.
- `player/dual_mode_parkour_rig.gd` — Unified OpenXR + PC FPS parkour grapple controller with multiplayer RPC sync.

## Quick Setup
1. Open your project in **Redot Cyber VR Edition**.
2. In the **Cyber Suite** editor dock:
   - **MP & VR tab**: Click **Apply Cyber Neon Editor Theme** and **Configure VR + Jolt 3D Defaults**.
   - **EOS / EGS tab**: Enter your Epic Developer Portal IDs (`product_id`, `sandbox_id`, `deployment_id`, `client_id`) and click **Save EOS Settings**. Keep **Dev Mock Mode** checked during local development.
   - For production Epic Online Services P2P, install `3ddelano/epic-online-services-godot` (EOSG) GDExtension — `EOSBridge` and `EasyMultiplayer` detect `IEOS` and `EOSGMultiplayerPeer` automatically.
   - **Discord tab**: Paste your Discord Developer Portal Application ID and click **Connect & Test Presence**.
   - **MCP AI tab**: Click **Start HTTP MCP Server**, then **Copy MCP JSON** and paste it into your AI client config (`http://127.0.0.1:6570/mcp`).

## Required InputMap Actions for `dual_mode_parkour_rig.gd`
- `move_left`, `move_right`, `move_forward`, `move_back`
- `jump`
- `grapple`
