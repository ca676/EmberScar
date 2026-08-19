// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Entry point: window/audio/font lifetime and the top-level screen loop.

#include <algorithm>
#include <optional>

#include "raylib.h"

#include "audio/audio.h"
#include "core/constants.h"
#include "game/game_engine.h"
#include "game/sprite_atlas.h"
#include "i18n/localization.h"
#include "input/input.h"
#include "platform/screen.h"
#include "ui/atlas_debug.h"
#include "ui/lobby.h"

namespace {

enum class AppScreen { Lobby, Raid };

// A frame that takes longer than this is treated as this long. Without the
// clamp, any stall -- dragging the window, alt-tabbing, a debugger breakpoint,
// a slow first frame after loading -- produces one enormous dt, and every
// position update in that frame becomes a huge jump: the player tunnels
// through platforms and bullets skip past their targets entirely. Capping dt
// means the world runs briefly in slow motion instead, which is invisible in
// practice and cannot break collision.
constexpr float MAX_FRAME_DELTA = 1.0f / 20.0f;

// Owns every subsystem that has to be torn down in a specific order.
//
// The ordering matters: raylib textures, fonts and sounds are GPU/driver
// handles that must be released while the window (and therefore the GL and
// audio context) is still alive. The previous single-function main() kept the
// atlas in a local variable, so its destructor ran *after* CloseWindow() and
// unloaded a texture into a destroyed context. Wrapping the lifetime in an
// object makes the correct order the only possible order, including on the
// early-return path when the atlas fails to load.
class Application {
public:
  bool Startup() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT,
               "Ember Scar - Tactical Extraction Shooter");
    if (!IsWindowReady()) {
      TraceLog(LOG_FATAL, "STARTUP: window creation failed");
      return false;
    }
    windowOpen_ = true;

    SetWindowMinSize(640, 450);
    SetTargetFPS(60);
    SetExitKey(0);

    LoadUiFont();
    Audio::g_audio.Init();
    LoadSettings();

    target_ =
        LoadRenderTexture(Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT);
    if (target_.texture.id == 0) {
      TraceLog(LOG_FATAL, "STARTUP: could not create the %dx%d render target",
               Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT);
      return false;
    }
    SetTextureFilter(target_.texture, TEXTURE_FILTER_BILINEAR);
    Screen::g_target = target_;

    if (Screen::g_fullscreen)
      Screen::ApplyFullscreen(true);

    if (!atlas_.Load()) {
      TraceLog(LOG_FATAL, "STARTUP: sprite atlas failed to load");
      return false;
    }
    return true;
  }

  ~Application() {
    // Reverse order of acquisition, all of it before CloseWindow().
    atlas_.Unload();
    if (target_.texture.id != 0)
      UnloadRenderTexture(target_);
    Screen::g_target = RenderTexture2D{};
    Audio::g_audio.Shutdown();
    UnloadUiFont();
    if (windowOpen_)
      CloseWindow();
  }

  Application() = default;
  Application(const Application &) = delete;
  Application &operator=(const Application &) = delete;

  const SpriteAtlas &Atlas() const { return atlas_; }

private:
  bool windowOpen_ = false;
  RenderTexture2D target_{};
  SpriteAtlas atlas_;
};

void DrawUnfocusedOverlay() {
  const int w = Constants::SCREEN_WIDTH;
  DrawRectangle(0, 0, w, Constants::SCREEN_HEIGHT, Fade(BLACK, 0.55f));
  const char *msg = "WINDOW NOT FOCUSED - CLICK HERE TO RESUME";
  DrawText(msg, w / 2 - MeasureText(msg, 24) / 2,
           Constants::SCREEN_HEIGHT / 2 - 12, 24, YELLOW);
  const char *sub = "Keyboard input only reaches the game while the window "
                    "has focus.";
  DrawText(sub, w / 2 - MeasureText(sub, 14) / 2,
           Constants::SCREEN_HEIGHT / 2 + 22, 14, LIGHTGRAY);
}

void DrawAbandonPrompt() {
  const int w = Constants::SCREEN_WIDTH;
  DrawRectangle(w / 2 - 290, 150, 580, 66, Fade(BLACK, 0.9f));
  DrawRectangleLines(w / 2 - 290, 150, 580, 66, RED);
  DrawText("ABANDON RAID? Press M again to confirm.", w / 2 - 250, 162, 20,
           RED);
  DrawText("You will LOSE all equipped gear and loot. This cannot be undone.",
           w / 2 - 250, 190, 14, YELLOW);
}

} // namespace

int main() {
  Application app;
  if (!app.Startup())
    return 1;

  Game2DEngine game;
  bool showAtlasDebug = false;
  int atlasDebugPage = 0;

  AppScreen screen = AppScreen::Lobby;
  LobbyTab lobbyTab = LobbyTab::Deploy;
  int selectedMap = 0;
  int deployStage = 0;
  GameMode pendingMode = GameMode::TacticalOps;
  float abandonConfirmTimer = 0.0f;

  while (!WindowShouldClose()) {
    const float dt = std::min(GetFrameTime(), MAX_FRAME_DELTA);

    // 全螢幕切換走可自訂的 ACT_FULLSCREEN（預設 F11）。ActionPressed 在重新
    // 綁定進行中會回傳 false，所以在設定頁抓按鍵時不會一邊寫綁定一邊切畫面。
    // Alt+Enter 保留成固定的第二組快速鍵，同樣要避開重新綁定狀態。
    if (ActionPressed(ACT_FULLSCREEN) ||
        (!RebindActive() && IsKeyPressed(KEY_ENTER) &&
         (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)))) {
      Screen::Toggle();
      SaveSettings();
    }

    const Rectangle letterbox = Screen::UpdateLetterbox();

    auto presentFrame = [&letterbox]() {
      BeginDrawing();
      ClearBackground(BLACK);
      DrawTexturePro(Screen::g_target.texture,
                     Rectangle{0.0f, 0.0f,
                               (float)Screen::g_target.texture.width,
                               -(float)Screen::g_target.texture.height},
                     letterbox, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
      EndDrawing();
    };

    Audio::g_audio.Update(dt);

    if (ActionPressed(ACT_MUTE)) {
      Audio::g_audio.ToggleMute();
      SaveSettings();
    }

    if (ActionPressed(ACT_ATLAS_DEBUG))
      showAtlasDebug = !showAtlasDebug;

    if (showAtlasDebug) {
      if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
        atlasDebugPage++;
      if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
        atlasDebugPage--;

      BeginTextureMode(Screen::g_target);
      DrawAtlasDebugOverlay(app.Atlas(), atlasDebugPage);
      EndTextureMode();
      presentFrame();
      continue;
    }

    if (screen == AppScreen::Lobby) {
      BeginTextureMode(Screen::g_target);
      bool startTutorial = false;
      std::optional<GameMode> chosen =
          DrawLobby(game, lobbyTab, selectedMap, deployStage, pendingMode, dt,
                    startTutorial);
      EndTextureMode();
      presentFrame();
      if (startTutorial) {
        game.Init(GameMode::TacticalOps, 0, true);
        deployStage = 0;
        screen = AppScreen::Raid;
        continue;
      }
      if (chosen.has_value()) {
        game.Init(*chosen, selectedMap);
        deployStage = 0;
        screen = AppScreen::Raid;
      }
      continue;
    }

    if (ActionPressed(ACT_ABANDON) && !game.isDead && !game.isVictory) {
      if (abandonConfirmTimer > 0.0f) {
        game.AbandonRaid();
        abandonConfirmTimer = 0.0f;
      } else {
        abandonConfirmTimer = 3.0f;
      }
    }
    if (abandonConfirmTimer > 0.0f)
      abandonConfirmTimer -= dt;

    if ((game.isDead || game.isVictory) &&
        (IsKeyPressed(KEY_ENTER) || ActionPressed(ACT_ABANDON) ||
         IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
      screen = AppScreen::Lobby;
      lobbyTab = LobbyTab::Deploy;
      deployStage = 0;
      abandonConfirmTimer = 0.0f;
      continue;
    }

    game.Update(dt);
    if (game.wantLobby) {
      game.wantLobby = false;
      screen = AppScreen::Lobby;
      continue;
    }

    BeginTextureMode(Screen::g_target);
    ClearBackground(BLACK);
    game.Draw(app.Atlas());
    if (!IsWindowFocused())
      DrawUnfocusedOverlay();
    if (abandonConfirmTimer > 0.0f)
      DrawAbandonPrompt();
    EndTextureMode();
    presentFrame();
  }

  return 0;
}
