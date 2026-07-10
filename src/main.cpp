#include <print>
#include <raylib.h>
#include <rlgl.h> // Required for rlPushMatrix, rlPopMatrix, rlTranslatef
#include <string>
#include <vector>

using namespace std;

// --- Modern Color Palette (Synthwave / Cyberpunk vibe) ---
constexpr Color COLOR_BG = {22, 22, 34, 255};       // Deep dark blue-navy
constexpr Color COLOR_FG = {230, 235, 255, 255};    // Crisp off-white for text
constexpr Color COLOR_ACCENT = {255, 46, 106, 255}; // Hot pink / Neon magenta
constexpr Color COLOR_PADDLE = {0, 223, 252, 255};  // Neon cyan
constexpr Color COLOR_SHADOW = {10, 10, 18, 150};   // Transparent shadow dark

// Global State for Game Juiciness
int player_score = 0;
int cpu_score = 0;
float screen_shake_intensity = 0.0f;
float score_flash_timer = 0.0f;
Color current_flash_color = COLOR_BG;

// Structure to track the ball's trail points
struct TrailPoint {
  Vector2 position;
  float alpha;
};

class Ball {
public:
  float x, y;
  int speed_x, speed_y;
  int radius;
  std::vector<TrailPoint> trail;
  const size_t MAX_TRAIL_SIZE = 12;
  float reset_delay_timer = 0.0f;

  void Draw() {
    // 1. Draw Fading Trail
    for (size_t i = 0; i < trail.size(); ++i) {
      Color trail_color = COLOR_ACCENT;
      trail_color.a = static_cast<unsigned char>(trail[i].alpha * 180);
      // Gradually shrink the trail circles
      float trail_radius =
          radius * (0.3f + 0.7f * (static_cast<float>(i) / trail.size()));
      DrawCircleV(trail[i].position, trail_radius, trail_color);
    }

    // 2. Draw Glow Layer (Layered transparent circles for bloom effect)
    DrawCircle(static_cast<int>(x), static_cast<int>(y), radius + 12,
               ColorAlpha(COLOR_ACCENT, 0.15f));
    DrawCircle(static_cast<int>(x), static_cast<int>(y), radius + 6,
               ColorAlpha(COLOR_ACCENT, 0.35f));

    // 3. Core Ball
    DrawCircle(static_cast<int>(x), static_cast<int>(y), radius, COLOR_ACCENT);
  }

  void ResetBall() {
    x = GetScreenWidth() / 2.0f;
    y = GetScreenHeight() / 2.0f;

    // Send the ball toward the player who lost the point
    speed_x *= -1;
    speed_y = (speed_y > 0) ? 7 : -7;

    // Clear trail so it doesn't stretch across the screen on reset
    trail.clear();

    // Trigger a 0.5 second pause after scoring
    reset_delay_timer = 0.5f;
  }

  void Update() {
    // Tick the delay timer down if it's active
    if (reset_delay_timer > 0.0f) {
      reset_delay_timer -= GetFrameTime();
      return;
    }

    // Update trail history
    trail.push_back({Vector2{x, y}, 1.0f});
    if (trail.size() > MAX_TRAIL_SIZE) {
      trail.erase(trail.begin());
    }
    for (auto &point : trail) {
      point.alpha -= 1.0f / MAX_TRAIL_SIZE;
      if (point.alpha < 0.0f)
        point.alpha = 0.0f;
    }

    x += speed_x;
    y += speed_y;

    // Bounce off top/bottom
    if (y + radius >= GetScreenHeight() || y - radius <= 0) {
      speed_y *= -1;
      // Prevent getting stuck inside limits
      if (y - radius <= 0)
        y = static_cast<float>(radius);
      if (y + radius >= GetScreenHeight())
        y = static_cast<float>(GetScreenHeight() - radius);
    }

    // Right wall -> Player scores
    if (x + radius >= GetScreenWidth()) {
      player_score++;
      screen_shake_intensity = 12.0f; // Trigger violent screen shake
      score_flash_timer = 0.25f;      // Trigger screen flash
      ResetBall();
    }

    // Left wall -> CPU scores
    if (x - radius <= 0) {
      cpu_score++;
      screen_shake_intensity = 12.0f;
      score_flash_timer = 0.25f;
      ResetBall();
    }
  }
};

class Paddle {
protected:
  void limitMovement() {
    if (y <= 0) {
      y = 0;
    } else if (y + height >= GetScreenHeight()) {
      y = GetScreenHeight() - height;
    }
  }

public:
  float x, y;
  float width, height;
  int speed;

  void Draw() {
    // Draw Shadow offset to the bottom right
    DrawRectangleRounded(Rectangle{x + 4, y + 6, width, height}, 0.4f, 4,
                         COLOR_SHADOW);
    // Draw Main Rounded Paddle
    DrawRectangleRounded(Rectangle{x, y, width, height}, 0.4f, 4, COLOR_PADDLE);
  }

  void Update() {
    if (IsKeyDown(KEY_UP)) {
      y -= speed;
    }
    if (IsKeyDown(KEY_DOWN)) {
      y += speed;
    }

    limitMovement();
  }
};

class CpuPaddle : public Paddle {
public:
  void Update(int ball_y) {
    if (y + height / 2 > ball_y) {
      y -= speed;
    }
    if (y + height / 2 < ball_y) {
      y += speed;
    }

    limitMovement();
  }
};

Ball ball;
Paddle player;
CpuPaddle cpu;

int main() {
  std::println("Starting the game");

  constexpr int SCREEN_WIDTH = 1280;
  constexpr int SCREEN_HEIGHT = 800;

  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Pong Game");
  SetTargetFPS(60);

  // Ball initialization
  ball.radius = 16; // Slightly reduced radius for better aesthetic proportion
  ball.x = SCREEN_WIDTH / 2.0f;
  ball.y = SCREEN_HEIGHT / 2.0f;
  ball.speed_x = 8;
  ball.speed_y = 8;

  // Player initialization
  player.width = 20;
  player.height = 130;
  player.x = 25; // Pushed slightly inward from the edge
  player.y = SCREEN_HEIGHT / 2.0f - player.height / 2.0f;
  player.speed = 8;

  // CPU initialization
  cpu.width = 20;
  cpu.height = 130;
  cpu.x = SCREEN_WIDTH - cpu.width - 25;
  cpu.y = SCREEN_HEIGHT / 2.0f - cpu.height / 2.0f;
  cpu.speed = 7; // Balanced speed tracking

  while (!WindowShouldClose()) {
    // --- 1. Update Game Timers and Effects ---
    float dt = GetFrameTime();

    if (score_flash_timer > 0.0f) {
      score_flash_timer -= dt;
    }

    if (screen_shake_intensity > 0.0f) {
      screen_shake_intensity -= dt * 25.0f; // Rapidly decay shake strength
      if (screen_shake_intensity < 0.0f)
        screen_shake_intensity = 0.0f;
    }

    // --- 2. Main Logic Execution ---
    ball.Update();
    player.Update();
    cpu.Update(static_cast<int>(ball.y));

    // Ball collision with player paddle
    if (CheckCollisionCircleRec(
            Vector2{ball.x, ball.y}, static_cast<float>(ball.radius),
            Rectangle{player.x, player.y, player.width, player.height})) {
      ball.speed_x = -ball.speed_x;
      // Prevent clipping by forcing ball completely outside the paddle front
      // surface
      ball.x = player.x + player.width + ball.radius;
    }

    // Ball collision with CPU paddle
    if (CheckCollisionCircleRec(
            Vector2{ball.x, ball.y}, static_cast<float>(ball.radius),
            Rectangle{cpu.x, cpu.y, cpu.width, cpu.height})) {
      ball.speed_x = -ball.speed_x;
      // Prevent clipping by forcing ball completely outside the paddle front
      // surface
      ball.x = cpu.x - ball.radius;
    }

    // --- 3. Screen Shake Calculations ---
    Vector2 camera_offset = {0.0f, 0.0f};
    if (screen_shake_intensity > 0.0f) {
      camera_offset.x = static_cast<float>(
          GetRandomValue(-static_cast<int>(screen_shake_intensity),
                         static_cast<int>(screen_shake_intensity)));
      camera_offset.y = static_cast<float>(
          GetRandomValue(-static_cast<int>(screen_shake_intensity),
                         static_cast<int>(screen_shake_intensity)));
    }

    // --- 4. Render Pipeline ---
    BeginDrawing();

    // Dynamic background calculation (flashes brighter momentarily on point
    // scores)
    if (score_flash_timer > 0.0f) {
      ClearBackground(ColorAlpha(COLOR_ACCENT, 0.4f));
    } else {
      ClearBackground(COLOR_BG);
    }

    // Apply screen shake matrix shift (Raylib-correct lower camelCase)
    rlPushMatrix();
    rlTranslatef(camera_offset.x, camera_offset.y, 0.0f);

    // Subtly Tinted Border Arena
    DrawRectangleLinesEx(
        Rectangle{10, 10, SCREEN_WIDTH - 20, SCREEN_HEIGHT - 20}, 3.0f,
        ColorAlpha(COLOR_FG, 0.15f));

    // Semi-transparent center dashed line
    for (int y = 20; y < SCREEN_HEIGHT - 20; y += 40) {
      DrawRectangle(SCREEN_WIDTH / 2 - 2, y, 4, 20, ColorAlpha(COLOR_FG, 0.2f));
    }

    // Minimalist Arcade Header Text
    DrawText("PONG", SCREEN_WIDTH / 2 - MeasureText("PONG", 22) / 2, 25, 22,
             ColorAlpha(COLOR_FG, 0.4f));
    DrawText("PLAYER", SCREEN_WIDTH / 4 - MeasureText("PLAYER", 16) / 2, 45, 16,
             ColorAlpha(COLOR_FG, 0.3f));
    DrawText("CPU", (SCREEN_WIDTH * 3 / 4) - MeasureText("CPU", 16) / 2, 45, 16,
             ColorAlpha(COLOR_FG, 0.3f));

    // High Fidelity Arcade Scoreboards (Always 2 digits)
    std::string player_score_str = TextFormat("%02i", player_score);
    std::string cpu_score_str = TextFormat("%02i", cpu_score);

    DrawText(player_score_str.c_str(),
             SCREEN_WIDTH / 4 - MeasureText(player_score_str.c_str(), 90) / 2,
             75, 90, COLOR_FG);
    DrawText(cpu_score_str.c_str(),
             (SCREEN_WIDTH * 3 / 4) -
                 MeasureText(cpu_score_str.c_str(), 90) / 2,
             75, 90, COLOR_FG);

    // Draw Game Entities
    ball.Draw();
    player.Draw();
    cpu.Draw();

    // Restore translation transformations matrix
    rlPopMatrix();

    EndDrawing();
  }

  CloseWindow();
  return 0;
}
