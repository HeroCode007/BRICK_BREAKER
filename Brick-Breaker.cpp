#include "raylib.h"
#include <vector>
#include <cmath>

// Window size
const int screenWidth = 880;
const int screenHeight = 600;

// Paddle properties (scaled to window size)
const float paddleWidthRatio = 0.139f;
const float paddleHeightRatio = 0.0347f; 
const float paddleSpeed = 900.0f;

// Ball properties (scaled to window size)
const float ballRadiusRatio = 0.0167f; 
float ballSpeedInitial = 600.0f; 

// Brick properties (scaled to window size)
const float brickWidthRatio = 0.0556f; 
const float brickHeightRatio = 0.0278f; 
const float brickPaddingRatio = 0.00926f; 
const float brickOffsetTopRatio = 0.0694f; 

// Structure for Brick
struct Brick {
    Rectangle rect;
    bool destroyed;
    Color color;
    int hitsRequired;
};

// Game states
enum GameScreen { INTRO, GAME };
GameScreen currentScreen = INTRO;

// Setup bricks and ball speed
void SetupBricks(std::vector<Brick>& bricks, Vector2& ballSpeed, int level, float screenWidth, float screenHeight) {
    bricks.clear();

    ballSpeed = { ballSpeedInitial / 2.0f, -ballSpeedInitial }; // Initial slight angle

    // Define brick layout per level
    int brickRowCount, brickColumnCount;
    switch (level) {
    case 1:
        brickRowCount = 2;
        brickColumnCount = 6; // 12 bricks
        break;
    case 2:
        brickRowCount = 4;
        brickColumnCount = 7; // 28 bricks
        break;
    case 3:
        brickRowCount = 5;
        brickColumnCount = 8; // 40 bricks
        break;
    case 4:
        brickRowCount = 5;
        brickColumnCount = 9; // 45 bricks
        break;
    default: // Level 5 and beyond
        brickRowCount = 5;
        brickColumnCount = 12; // 60 bricks
        break;
    }

    // Calculate brick dimensions based on window size
    float brickWidth = screenWidth * brickWidthRatio;
    float brickHeight = screenHeight * brickHeightRatio;
    float brickPadding = screenWidth * brickPaddingRatio;
    float brickOffsetTop = screenHeight * brickOffsetTopRatio;

    // Center the bricks
    float brickOffsetLeft = (screenWidth - (brickColumnCount * (brickWidth + brickPadding) - brickPadding)) / 2.0f;

    for (int row = 0; row < brickRowCount; row++) {
        for (int col = 0; col < brickColumnCount; col++) {
            Brick brick;
            brick.rect.x = brickOffsetLeft + col * (brickWidth + brickPadding);
            brick.rect.y = brickOffsetTop + row * (brickHeight + brickPadding);
            brick.rect.width = brickWidth;
            brick.rect.height = brickHeight;
            brick.destroyed = false;
            brick.hitsRequired = std::min(1 + (level - 1) / 2, 3); // Higher levels need more hits
            brick.color = Color{
                (unsigned char)(255 - row * 20),
                (unsigned char)(50 + row * 20),
                (unsigned char)(150),
                (unsigned char)(255 - (brick.hitsRequired - 1) * 50) // Fade opacity for hits
            };
            bricks.push_back(brick);
        }
    }
}

int main() {
    InitWindow(screenWidth, screenHeight, "Classic Brick Breaker - Syed Saif Ali");
    InitAudioDevice();
    Texture2D background = LoadTexture("bg.jpg");


    Sound soundPaddleHit = LoadSound("paddle-hit.wav");
    Sound soundBrickHit = LoadSound("brick-hit.wav");
    SetTargetFPS(60);

    Rectangle paddle;
    Vector2 ballPos;
    Vector2 ballSpeed;
    std::vector<Brick> bricks;
    int score = 0;
    int highScore = 0;
    int lives = 3;
    int level = 1; // Start at level 1
    bool gameOver = false;
    bool paused = false;
    float levelUpTimer = 0.0f;

    auto ResetGame = [&](bool newLevel = false) {
        float paddleWidth = screenWidth * paddleWidthRatio;
        float paddleHeight = screenHeight * paddleHeightRatio;
        paddle = { (screenWidth - paddleWidth) / 2, screenHeight - paddleHeight * 2, paddleWidth, paddleHeight };
        if (newLevel) {
            ballSpeedInitial *= 1.1f; // Increase speed by 10% per level
        }
        SetupBricks(bricks, ballSpeed, level, screenWidth, screenHeight);
        ballPos = { screenWidth / 2.0f, screenHeight / 2.0f };
        if (!newLevel) {
            score = 0;
            lives = 3;
            level = 1;
            ballSpeedInitial = 600.0f; // Reset speed on full reset
        }
        gameOver = false;
        paused = false;
        levelUpTimer = 0.0f;
        };

    ResetGame();

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();

        if (currentScreen == INTRO) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                currentScreen = GAME;
                ResetGame();
            }

            BeginDrawing();
            ClearBackground(BLACK);
            DrawText("CLASSIC BRICK BREAKER", screenWidth / 2 - MeasureText("CLASSIC BRICK BREAKER", 40) / 2, screenHeight * 0.167f, 40, WHITE);
            DrawText("by Syed Saif Ali", screenWidth / 2 - MeasureText("by Syed Saif Ali", 30) / 2, screenHeight * 0.25f, 30, GRAY);
            DrawText("Use LEFT and RIGHT ARROWS to move paddle", screenWidth / 2 - MeasureText("Use LEFT and RIGHT ARROWS to move paddle", 25) / 2, screenHeight * 0.375f, 25, YELLOW);
            DrawText("Press 'P' to Pause/Unpause during game", screenWidth / 2 - MeasureText("Press 'P' to Pause/Unpause during game", 25) / 2, screenHeight * 0.431f, 25, BLUE);
            DrawText("Press 'R' to Restart during game", screenWidth / 2 - MeasureText("Press 'R' to Restart during game", 25) / 2, screenHeight * 0.486f, 25, PURPLE);
            DrawText(TextFormat("High Score: %d", highScore), screenWidth / 2 - MeasureText(TextFormat("High Score: %d", highScore), 25) / 2, screenHeight * 0.542f, 25, WHITE);
            DrawText("Press ENTER or SPACE to Start", screenWidth / 2 - MeasureText("Press ENTER or SPACE to Start", 28) / 2, screenHeight * 0.625f, 28, WHITE);
            EndDrawing();
            continue;
        }

        // Toggle pause
        if (IsKeyPressed(KEY_P)) {
            paused = !paused;
        }

        if (IsKeyPressed(KEY_R)) {
            currentScreen = INTRO;
            if (score > highScore) highScore = score;
        }

        if (!gameOver && !paused) {
            // Update level-up timer
            if (levelUpTimer > 0) {
                levelUpTimer -= deltaTime;
            }

            // Paddle movement
            float paddleWidth = screenWidth * paddleWidthRatio;
            if (IsKeyDown(KEY_RIGHT) && (paddle.x + paddleWidth < screenWidth))
                paddle.x += paddleSpeed * deltaTime;
            if (IsKeyDown(KEY_LEFT) && (paddle.x > 0))
                paddle.x -= paddleSpeed * deltaTime;

            // Ball movement
            ballPos.x += ballSpeed.x * deltaTime;
            ballPos.y += ballSpeed.y * deltaTime;

            // Wall collisions
            float ballRadius = screenHeight * ballRadiusRatio;
            if (ballPos.x - ballRadius <= 0) {
                ballPos.x = ballRadius;
                ballSpeed.x *= -1;
            }
            if (ballPos.x + ballRadius >= screenWidth) {
                ballPos.x = screenWidth - ballRadius;
                ballSpeed.x *= -1;
            }
            if (ballPos.y - ballRadius <= 0) {
                ballPos.y = ballRadius;
                ballSpeed.y *= -1;
            }

            // Paddle collision
            Rectangle ballRect = { ballPos.x - ballRadius, ballPos.y - ballRadius, ballRadius * 2, ballRadius * 2 };
            if (CheckCollisionRecs(ballRect, paddle)) {
                float paddleHeight = screenHeight * paddleHeightRatio;
                ballPos.y = paddle.y - ballRadius;
                ballSpeed.y *= -1;
                float hitPos = (ballPos.x - paddle.x) / paddleWidth;
                ballSpeed.x = (hitPos - 0.5f) * 2.0f * ballSpeedInitial;
                // Normalize speed to maintain consistent magnitude
                float speedMagnitude = sqrt(ballSpeed.x * ballSpeed.x + ballSpeed.y * ballSpeed.y);
                if (speedMagnitude > 0) {
                    ballSpeed.x = (ballSpeed.x / speedMagnitude) * ballSpeedInitial;
                    ballSpeed.y = (ballSpeed.y / speedMagnitude) * ballSpeedInitial;
                }
                PlaySound(soundPaddleHit);
            }

            // Brick collisions
            for (auto& brick : bricks) {
                if (!brick.destroyed && CheckCollisionRecs(ballRect, brick.rect)) {
                    brick.hitsRequired--;
                    if (brick.hitsRequired <= 0) {
                        brick.destroyed = true;
                        score += 10 * level; // Bonus points for higher levels
                    }
                    else {
                        brick.color.a = (unsigned char)(255 - (brick.hitsRequired - 1) * 50); // Fade on hit
                    }

                    // Improved collision direction detection
                    float overlapLeft = (ballPos.x + ballRadius) - brick.rect.x;
                    float overlapRight = (brick.rect.x + brick.rect.width) - (ballPos.x - ballRadius);
                    float overlapTop = (ballPos.y + ballRadius) - brick.rect.y;
                    float overlapBottom = (brick.rect.y + brick.rect.height) - (ballPos.y - ballRadius);

                    float minOverlap = std::min({ overlapLeft, overlapRight, overlapTop, overlapBottom });

                    if (minOverlap == overlapLeft || minOverlap == overlapRight) {
                        ballSpeed.x *= -1;
                    }
                    else {
                        ballSpeed.y *= -1;
                    }

                    PlaySound(soundBrickHit);
                    break;
                }
            }

            // Ball falls - lose a life
            if (ballPos.y - ballRadius > screenHeight) {
                lives--;
                if (lives > 0) {
                    ballPos = { screenWidth / 2.0f, screenHeight / 2.0f };
                    ballSpeed = { ballSpeedInitial / 2.0f, -ballSpeedInitial };
                }
                else {
                    gameOver = true;
                    if (score > highScore) highScore = score;
                }
            }

            // Win condition - advance to next level
            bool allDestroyed = true;
            for (auto& b : bricks) {
                if (!b.destroyed) {
                    allDestroyed = false;
                    break;
                }
            }
            if (allDestroyed) {
                level++;
                levelUpTimer = 2.0f; // Show level-up message for 2 seconds
                ResetGame(true); // Reset for new level
            }
        }

        BeginDrawing();
        ClearBackground(BLACK);

        // Draw background
        DrawTextureEx(background, { 0, 0 }, 0.0f,
            (float)screenWidth / background.width,
            WHITE);

        // Add dim overlay (darkens background so objects pop)
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.4f));

        // Paddle with outline
        DrawRectangleRec(paddle, SKYBLUE);
        DrawRectangleLinesEx(paddle, 2, WHITE);

        // Ball with outline + shadow
        float ballRadius = screenHeight * ballRadiusRatio;
        DrawCircleV({ ballPos.x + 2, ballPos.y + 2 }, ballRadius, Fade(BLACK, 0.5f)); // shadow
        DrawCircleV(ballPos, ballRadius, RED);
        DrawCircleLines((int)ballPos.x, (int)ballPos.y, ballRadius, WHITE);

        // Bricks with outline
        for (const auto& brick : bricks)
            if (!brick.destroyed) {
                DrawRectangleRec(brick.rect, brick.color);
                DrawRectangleLinesEx(brick.rect, 2, BLACK);
            }

        // HUD (text)
        DrawText(TextFormat("Score: %d", score), screenWidth * 0.0185f, screenHeight * 0.0139f, 20, WHITE);
        DrawText(TextFormat("Lives: %d", lives), screenWidth * 0.907f, screenHeight * 0.0139f, 20, WHITE);
        DrawText(TextFormat("Level: %d", level), screenWidth / 2 - MeasureText(TextFormat("Level: %d", level), 20) / 2, screenHeight * 0.0139f, 20, WHITE);

        // Messages
        if (paused)
            DrawText("PAUSED - Press P to Resume", screenWidth / 2 - MeasureText("PAUSED - Press P to Resume", 20) / 2, screenHeight / 2 - 20, 20, YELLOW);
        else if (gameOver)
            DrawText("GAME OVER! Press R to return to Title", screenWidth / 2 - MeasureText("GAME OVER! Press R to return to Title", 20) / 2, screenHeight / 2 - 20, 20, YELLOW);
        else if (levelUpTimer > 0)
            DrawText(TextFormat("Level %d Complete! Starting Level %d", level - 1, level), screenWidth / 2 - MeasureText(TextFormat("Level %d Complete! Starting Level %d", level - 1, level), 20) / 2, screenHeight / 2 - 20, 20, GREEN);

        EndDrawing();

    }

    UnloadSound(soundPaddleHit);
    UnloadSound(soundBrickHit);
    UnloadTexture(background);

    CloseAudioDevice();
    CloseWindow();

    return 0;
}