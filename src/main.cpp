#include <print>
#include <raylib.h>

using namespace std;

int player_score = 0;
int cpu_score = 0;

class Ball {
public:
  float x, y;
  int speed_x, speed_y;
  int radius;

  void Draw() { DrawCircle(x, y, radius, WHITE); }

  void ResetBall() {
    x = GetScreenWidth() / 2.0f;
    y = GetScreenHeight() / 2.0f;

    // Send the ball toward the player who lost the point
    speed_x *= -1;
    speed_y = (speed_y > 0) ? 7 : -7;
  }

  void Update() {
    x += speed_x;
    y += speed_y;

    // Bounce off top/bottom
    if (y + radius >= GetScreenHeight() || y - radius <= 0) {
      speed_y *= -1;
    }

    // Right wall -> Player scores
    if (x + radius >= GetScreenWidth()) {
      player_score++;
      ResetBall();
    }

    // Left wall -> CPU scores
    if (x - radius <= 0) {
      cpu_score++;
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

  void Draw() { DrawRectangle(x, y, width, height, WHITE); }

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

  const int SCREEN_WIDTH = 1280;
  const int SCREEN_HEIGHT = 800;

  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Pong Game");
  SetTargetFPS(60);

  // Ball
  ball.radius = 20;
  ball.x = SCREEN_WIDTH / 2.0f;
  ball.y = SCREEN_HEIGHT / 2.0f;
  ball.speed_x = 7;
  ball.speed_y = 7;

  // Player
  player.width = 25;
  player.height = 120;
  player.x = 10;
  player.y = SCREEN_HEIGHT / 2 - player.height / 2;
  player.speed = 6;

  // CPU
  cpu.width = 25;
  cpu.height = 120;
  cpu.x = SCREEN_WIDTH - cpu.width - 10;
  cpu.y = SCREEN_HEIGHT / 2 - cpu.height / 2;
  cpu.speed = 6;

  while (!WindowShouldClose()) {
    // Update
    ball.Update();
    player.Update();
    cpu.Update(ball.y);

    // Ball collision with player paddle
    if (CheckCollisionCircleRec(
            Vector2{ball.x, ball.y}, ball.radius,
            Rectangle{player.x, player.y, player.width, player.height})) {
      ball.speed_x *= -1;
    }

    // Ball collision with CPU paddle
    if (CheckCollisionCircleRec(
            Vector2{ball.x, ball.y}, ball.radius,
            Rectangle{cpu.x, cpu.y, cpu.width, cpu.height})) {
      ball.speed_x *= -1;
    }

    // Draw
    BeginDrawing();
    ClearBackground(BLACK);

    // Center dashed line
    for (int y = 0; y < SCREEN_HEIGHT; y += 30) {
      DrawRectangle(SCREEN_WIDTH / 2 - 2, y, 4, 20, WHITE);
    }

    // Scores
    DrawText(TextFormat("%i", player_score), SCREEN_WIDTH / 4, 20, 80, WHITE);

    DrawText(TextFormat("%i", cpu_score), SCREEN_WIDTH * 3 / 4, 20, 80, WHITE);

    ball.Draw();
    player.Draw();
    cpu.Draw();

    EndDrawing();
  }

  CloseWindow();
  return 0;
}
