# Configure Claude Code via settings.json

This guide helps you set up custom API endpoints and model mappings for Claude Code (the terminal-based agent). The configuration file is a standard JSON file located in your home directory.

---

## Step 1: Locate or Create the File

The file path depends on your operating system:

- **Linux / macOS**

  ```text
  ~/.claude/settings.json
  ```

- **Windows**

  ```text
  %USERPROFILE%\.claude\settings.json
  ```

> [!IMPORTANT]
> If the file does not exist, create it manually. Make sure it is named `settings` (not `setting`).

## Step 2: Edit with Your Configuration

1. Open the file in any text editor and paste the following template. Replace the placeholder values with your actual provider information:

   ```json
   {
     "includeCoAuthoredBy": false,
     "env": {
       "ANTHROPIC_BASE_URL": "https://your-provider-api.example.com",
       "ANTHROPIC_AUTH_TOKEN": "sk-your-api-key-here",
       "ANTHROPIC_DEFAULT_OPUS_MODEL": "deepseek-v4-flash[1m]",
       "ANTHROPIC_DEFAULT_SONNET_MODEL": "deepseek-v4-flash[1m]",
       "ANTHROPIC_DEFAULT_HAIKU_MODEL": "deepseek-v4-flash[1m]"
     }
   }
   ```

2. Switch to VS Code and press `Ctrl+Shift+P` to open **Preferences: Open User Settings (JSON)**.
3. Add the following entry underneath `"claudeCode.preferredLocation": "panel"`:

   ```json
   ,
   "claudeCode.environmentVariables": [
     { "name": "ANTHROPIC_BASE_URL", "value": "https://xxxx" },
     { "name": "ANTHROPIC_AUTH_TOKEN", "value": "xxxx" }
   ]
   ```

> [!TIP]
> - **includeCoAuthoredBy** — Set to `false` to omit "Co-Authored-By: Claude" from commit messages.
> - **ANTHROPIC_BASE_URL** — The base URL of your API provider (not DeepSeek's official endpoint). It must be compatible with Anthropic's message format.
> - **ANTHROPIC_AUTH_TOKEN** — Your API key from the provider.
> - **The three model variables** — Model identifiers for different complexity tiers. You can use the same model name for all three to avoid "model not found" errors.

> [!IMPORTANT]
> - `ANTHROPIC_BASE_URL` must point to a provider/middleware that speaks the Anthropic-compatible protocol. Directly using DeepSeek's own URL will not work because the request formats differ.
> - Setting all three model fields to the same value is safe and prevents missing-model errors.

## Step 3: Save, Restart, and Verify

1. Save the file.
2. Close and reopen VS Code (or restart the Claude Code terminal session).
3. Run a simple conversation with Claude Code, e.g., "List files in the current directory" or "Create a small Python script."
4. If everything works, Claude will respond using your configured backend.

> [!TIP]
> To double-check which settings are loaded, type the following inside Claude Code:
>
> ```text
> /status
> ```
>
> Look for the line starting with "Setting sources" — it should list your user-level config file.

> [!NOTE]
> - Variable names and model identifiers may change over time. This guide was written in September 2026. Always refer to your provider's latest documentation if something fails.
> - The `~/.claude/settings.json` file applies globally to all projects on your machine. For per-project overrides, place a `.claude/settings.json` inside the project root (not tracked by Git by default) or a `.claude/settings.local.json` (local only).

Happy coding! ✅
