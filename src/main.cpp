#include <print>
#include <raylib.h>

using namespace std;

class Ball {
public:
  float x, y;
  int speed_x, speed_y;
  int radius;

  void Draw() { DrawCircle(x, y, radius, WHITE); }
  void Update() {
    x += speed_x;
    y += speed_y;
    if (y + radius >= GetScreenHeight() || y - radius <= 0) {
      speed_y *= -1;
    }
    if (x + radius >= GetScreenWidth() || x - radius <= 0) {
      speed_x *= -1;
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
      y = y - speed;
    }
    if (IsKeyDown(KEY_DOWN)) {
      y = y + speed;
    }
    limitMovement();
  }
};

class CpuPaddle : public Paddle {
public:
  void Update(int ball_y) {
    if (y + height / 2 > ball_y) {
      y = y - speed;
    }
    if (y + height / 2 < ball_y) {
      y = y + speed;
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

  ball.radius = 20;
  ball.x = SCREEN_WIDTH / 2;
  ball.y = SCREEN_HEIGHT / 2;
  ball.speed_x = 7;
  ball.speed_y = 7;

  player.width = 25;
  player.height = 120;
  player.x = 10;
  player.y = SCREEN_HEIGHT / 2 - player.height / 2;
  player.speed = 6;

  cpu.width = 25;
  cpu.height = 120;
  cpu.x = SCREEN_WIDTH - player.width - 10;
  cpu.y = SCREEN_HEIGHT / 2 - cpu.height / 2;
  cpu.speed = 6;

  while (WindowShouldClose() == false) {
    BeginDrawing();
    ClearBackground(BLACK);
    // Updating
    ball.Update();
    player.Update();
    cpu.Update(ball.y);

    // Checking for collisions
    if (CheckCollisionCircleRec(
            Vector2{ball.x, ball.y}, ball.radius,
            Rectangle{player.x, player.y, player.width, player.height})) {
      ball.speed_x *= -1;
    };
    if (CheckCollisionCircleRec(
            Vector2{ball.x, ball.y}, ball.radius,
            Rectangle{cpu.x, cpu.y, cpu.width, cpu.height})) {
      ball.speed_x *= -1;
    };

    // Drawing
    DrawLine(SCREEN_WIDTH / 2, 0, SCREEN_WIDTH / 2, SCREEN_WIDTH, WHITE);
    ball.Draw();
    player.Draw();
    cpu.Draw();

    EndDrawing();
  }

  CloseWindow();
  return 0;
}
