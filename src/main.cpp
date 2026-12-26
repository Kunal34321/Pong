
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <optional>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>
#include <vector>
#include <cstdint>

// =====================================
// GAME STATES
// =====================================
enum class GameState
{
    MainMenu,
    Playing,
    Paused,
    GameOver
};

// =====================================
// BUTTON CLASS
// =====================================

struct Button
{
    sf::RectangleShape shape;
    sf::Text text;

    Button(
        const sf::Font& font,
        const std::string& label,
        sf::Vector2f position,
        sf::Vector2f size
    )
        : shape(size), text(font, label, 24)
    {
        shape.setPosition(position);
        shape.setFillColor(sf::Color(45, 45, 45));
        shape.setOutlineColor(sf::Color::White);
        shape.setOutlineThickness(2.f);

        sf::FloatRect bounds = text.getLocalBounds();

        text.setOrigin({
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });

        text.setPosition({
            position.x + size.x / 2.f,
            position.y + size.y / 2.f
        });

        text.setFillColor(sf::Color::White);
    }
};

// =====================================
// VISUAL EFFECT DATA
// =====================================

struct TrailDot
{
    sf::Vector2f position;
    float lifetime;
};

struct Particle
{
    sf::CircleShape shape;
    sf::Vector2f velocity;
    float lifetime;
    float maxLifetime;
};

// =====================================
// MAIN FUNCTION
// =====================================

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({800, 600}),
        "Pong - Player vs Computer"
    );

    window.setFramerateLimit(60);

    // Load font
    sf::Font font;

    if (!font.openFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        std::cout << "Could not load font!" << std::endl;
        return 1;
    }
    // =====================================
    // SOUND EFFECTS
    // =====================================

    // Sound buffers keep the audio data in memory.
    sf::SoundBuffer paddleBuffer;
    sf::SoundBuffer wallBuffer;
    sf::SoundBuffer victoryBuffer;

    if (!paddleBuffer.loadFromFile("assets/sounds/paddle.wav"))
        std::cout << "Could not load paddle.wav\n";

    if (!wallBuffer.loadFromFile("assets/sounds/wall.wav"))
        std::cout << "Could not load wall.wav\n";

    if (!victoryBuffer.loadFromFile("assets/sounds/game-over.wav"))
        std::cout << "Could not load game-over.wav\n";

    // Sound objects play audio from their corresponding buffers.
    sf::Sound paddleSound(paddleBuffer);
    sf::Sound wallSound(wallBuffer);
    sf::Sound victorySound(victoryBuffer);

    // =====================================
    // GAME OBJECTS
    // =====================================

    sf::RectangleShape player({15.f, 100.f});
    player.setPosition({30.f, 250.f});
    player.setFillColor(sf::Color::White);

    sf::RectangleShape computer({15.f, 100.f});
    computer.setPosition({755.f, 250.f});
    computer.setFillColor(sf::Color::White);

    const float ballRadius = 10.f;

    sf::CircleShape ball(ballRadius);
    ball.setOrigin({ballRadius, ballRadius});
    ball.setPosition({400.f, 300.f});
    ball.setFillColor(sf::Color::White);

    sf::Vector2f ballVelocity(300.f, 200.f);

    // =====================================
    // VISUAL EFFECT SETTINGS
    // =====================================

    std::vector<TrailDot> ballTrail;
    std::vector<Particle> particles;

    float trailTimer = 0.f;
    float screenFlashTimer = 0.f;

    // Random generator is also used by the computer AI.

    sf::RectangleShape divider({4.f, 20.f});
    divider.setFillColor(sf::Color(150, 150, 150));

    // =====================================
    // SCOREBOARD
    // =====================================

    int playerPoints = 0;
    int computerPoints = 0;

    sf::Text playerScore(font, "0", 45);
    playerScore.setPosition({300.f, 30.f});

    sf::Text computerScore(font, "0", 45);
    computerScore.setPosition({470.f, 30.f});

    // =====================================
    // GAME SETTINGS
    // =====================================

    GameState gameState = GameState::MainMenu;

    sf::Clock clock;

    float playerSpeed = 400.f;

    // AI settings
    float aiSpeed = 280.f;
    float aiReactionDelay = 0.16f;
    float aiError = 45.f;

    float aiTimer = 0.f;
    float aiTargetY = 300.f;

    std::mt19937 generator(std::random_device{}());

    // Create a small burst of particles at a collision point.
    auto spawnParticles = [&](sf::Vector2f position, sf::Color color, int amount)
    {
        std::uniform_real_distribution<float> angleDistribution(0.f, 6.28318f);
        std::uniform_real_distribution<float> speedDistribution(45.f, 190.f);
        std::uniform_real_distribution<float> lifeDistribution(0.18f, 0.42f);
        std::uniform_real_distribution<float> sizeDistribution(2.f, 4.f);

        for (int i = 0; i < amount; ++i)
        {
            float angle = angleDistribution(generator);
            float speed = speedDistribution(generator);
            float life = lifeDistribution(generator);

            Particle particle;
            particle.shape.setRadius(sizeDistribution(generator));
            particle.shape.setOrigin({particle.shape.getRadius(), particle.shape.getRadius()});
            particle.shape.setPosition(position);
            particle.shape.setFillColor(color);
            particle.velocity = {std::cos(angle) * speed, std::sin(angle) * speed};
            particle.lifetime = life;
            particle.maxLifetime = life;
            particles.push_back(particle);
        }
    };

    float serveDirection = 1.f;

    // Difficulty:
    // 0 = Easy
    // 1 = Normal
    // 2 = Hard
    // 3 = Impossible

    int selectedDifficulty = 1;
    // Match settings
    int winningScore = 10;

    // Match winner
    std::string winnerName = "";

    // =====================================
    // DIFFICULTY FUNCTION
    // =====================================

    auto setDifficulty = [&](int difficulty)
    {
        selectedDifficulty = difficulty;

        switch (difficulty)
        {
            case 0:
                aiSpeed = 180.f;
                aiReactionDelay = 0.35f;
                aiError = 90.f;
                break;

            case 1:
                aiSpeed = 280.f;
                aiReactionDelay = 0.16f;
                aiError = 45.f;
                break;

            case 2:
                aiSpeed = 390.f;
                aiReactionDelay = 0.07f;
                aiError = 15.f;
                break;

            case 3:
                aiSpeed = 600.f;
                aiReactionDelay = 0.02f;
                aiError = 0.f;
                break;
        }
    };

    // =====================================
    // RESET GAME FUNCTION
    // =====================================

    auto resetGame = [&]()
    {
        playerPoints = 0;
        computerPoints = 0;
        winnerName = "";

        playerScore.setString("0");
        computerScore.setString("0");

        player.setPosition({30.f, 250.f});
        computer.setPosition({755.f, 250.f});

        ball.setPosition({400.f, 300.f});

        ballVelocity = {
            300.f,
            200.f
        };

        serveDirection = 1.f;

        aiTimer = 0.f;
        aiTargetY = 300.f;
        ballTrail.clear();
        particles.clear();
        screenFlashTimer = 0.f;
        trailTimer = 0.f;
    };

    // =====================================
    // RESET BALL FUNCTION
    // =====================================

    auto resetBall = [&]()
    {
        ball.setPosition({400.f, 300.f});

        ballVelocity.x = 300.f * serveDirection;
        ballVelocity.y = 200.f;

        aiTimer = 0.f;
        aiTargetY = 300.f;
        ballTrail.clear();
        trailTimer = 0.f;
    };

    // =====================================
    // MENU BUTTONS
    // =====================================

    Button playButton(
        font, "PLAY",
        {300.f, 175.f}, {200.f, 55.f}
    );

    Button easyButton(
        font, "EASY",
        {35.f, 320.f}, {165.f, 55.f}
    );

    Button normalButton(
        font, "NORMAL",
        {225.f, 320.f}, {165.f, 55.f}
    );

    Button hardButton(
        font, "HARD",
        {415.f, 320.f}, {165.f, 55.f}
    );

    Button impossibleButton(
        font, "IMPOSSIBLE",
        {605.f, 320.f}, {165.f, 55.f}
    );

    Button exitButton(
        font, "EXIT",
        {300.f, 485.f}, {200.f, 50.f}
    );

    // Match length buttons
    Button shortMatchButton(
        font, "5 POINTS",
        {145.f, 405.f}, {155.f, 45.f}
    );

    Button standardMatchButton(
        font, "10 POINTS",
        {325.f, 405.f}, {155.f, 45.f}
    );

    Button longMatchButton(
        font, "15 POINTS",
        {505.f, 405.f}, {155.f, 45.f}
    );

    // Pause menu buttons

    Button resumeButton(
        font, "RESUME",
        {300.f, 205.f}, {200.f, 50.f}
    );

    Button restartButton(
        font, "RESTART",
        {300.f, 280.f}, {200.f, 50.f}
    );

    Button menuButton(
        font, "MAIN MENU",
        {300.f, 355.f}, {200.f, 50.f}
    );

    Button quitButton(
        font, "QUIT",
        {300.f, 430.f}, {200.f, 50.f}
    );

    // Game Over buttons
    Button rematchButton(
        font, "REMATCH",
        {300.f, 330.f}, {200.f, 50.f}
    );

    Button gameOverMenuButton(
        font, "MAIN MENU",
        {300.f, 405.f}, {200.f, 50.f}
    );

    // =====================================
    // MENU TEXT
    // =====================================

    sf::Text title(font, "PONG", 65);
    title.setPosition({310.f, 65.f});

    sf::Text subtitle(
        font,
        "PLAYER VS COMPUTER",
        20
    );
    subtitle.setPosition({280.f, 135.f});

    sf::Text difficultyLabel(
        font,
        "SELECT DIFFICULTY",
        22
    );
    difficultyLabel.setPosition({290.f, 265.f});

    sf::Text pauseTitle(
        font,
        "PAUSED",
        55
    );
    pauseTitle.setPosition({305.f, 100.f});

    sf::Text matchLengthLabel(
        font,
        "MATCH LENGTH",
        22
    );
    matchLengthLabel.setPosition({320.f, 378.f});

    sf::Text gameOverTitle(
        font,
        "GAME OVER",
        55
    );
    gameOverTitle.setPosition({250.f, 105.f});

    sf::Text winnerText(
        font,
        "",
        30
    );
    winnerText.setPosition({300.f, 220.f});

    sf::Text finalScoreText(
        font,
        "",
        27
    );
    finalScoreText.setPosition({300.f, 270.f});

    // =====================================
    // BUTTON DRAWING FUNCTION
    // =====================================

    auto drawButton = [&](Button& button, bool selected = false)
    {
        sf::Vector2f mousePosition =
            window.mapPixelToCoords(
                sf::Mouse::getPosition(window)
            );

        bool hovered =
            button.shape.getGlobalBounds().contains(mousePosition);

        if (selected)
        {
            button.shape.setFillColor(
                sf::Color(30, 110, 65)
            );
        }
        else if (hovered)
        {
            button.shape.setFillColor(
                sf::Color(90, 90, 90)
            );
        }
        else
        {
            button.shape.setFillColor(
                sf::Color(35, 35, 35)
            );
        }

        window.draw(button.shape);
        window.draw(button.text);
    };

    // =====================================
    // MAIN GAME LOOP
    // =====================================

    while (window.isOpen())
    {
        float deltaTime = clock.restart().asSeconds();

        if (deltaTime > 0.05f)
            deltaTime = 0.05f;

        // Update the screen flash and particle animations.
        if (screenFlashTimer > 0.f)
            screenFlashTimer = std::max(0.f, screenFlashTimer - deltaTime);

        for (auto& dot : ballTrail)
            dot.lifetime -= deltaTime;

        ballTrail.erase(
            std::remove_if(ballTrail.begin(), ballTrail.end(),
                [](const TrailDot& dot) { return dot.lifetime <= 0.f; }),
            ballTrail.end()
        );

        for (auto& particle : particles)
        {
            particle.lifetime -= deltaTime;
            particle.shape.move(particle.velocity * deltaTime);
            particle.velocity *= 0.96f;

            float alphaRatio = std::clamp(
                particle.lifetime / particle.maxLifetime, 0.f, 1.f);
            sf::Color color = particle.shape.getFillColor();
            color.a = static_cast<std::uint8_t>(255.f * alphaRatio);
            particle.shape.setFillColor(color);
        }

        particles.erase(
            std::remove_if(particles.begin(), particles.end(),
                [](const Particle& particle) { return particle.lifetime <= 0.f; }),
            particles.end()
        );

        // =================================
        // EVENT HANDLING
        // =================================

        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }

            // KEYBOARD INPUT
            if (const auto* key =
                event->getIf<sf::Event::KeyPressed>())
            {
                if (gameState == GameState::MainMenu)
                {
                    if (key->code == sf::Keyboard::Key::Enter)
                    {
                        resetGame();
                        gameState = GameState::Playing;
                    }

                    if (key->code == sf::Keyboard::Key::Num1)
                        setDifficulty(0);

                    if (key->code == sf::Keyboard::Key::Num2)
                        setDifficulty(1);

                    if (key->code == sf::Keyboard::Key::Num3)
                        setDifficulty(2);

                    if (key->code == sf::Keyboard::Key::Num4)
                        setDifficulty(3);

                    if (key->code == sf::Keyboard::Key::Escape)
                        window.close();
                }

                else if (gameState == GameState::Playing)
                {
                    if (key->code == sf::Keyboard::Key::Escape)
                    {
                        gameState = GameState::Paused;
                    }
                }

                else if (gameState == GameState::Paused)
                {
                    if (key->code == sf::Keyboard::Key::Escape)
                    {
                        gameState = GameState::Playing;
                    }

                    if (key->code == sf::Keyboard::Key::R)
                    {
                        resetGame();
                        gameState = GameState::Playing;
                    }

                    if (key->code == sf::Keyboard::Key::M)
                    {
                        gameState = GameState::MainMenu;
                    }

                    if (key->code == sf::Keyboard::Key::Q)
                    {
                        window.close();
                    }
                }

                else if (gameState == GameState::GameOver)
                {
                    if (key->code == sf::Keyboard::Key::Enter ||
                        key->code == sf::Keyboard::Key::R)
                    {
                        resetGame();
                        gameState = GameState::Playing;
                    }

                    if (key->code == sf::Keyboard::Key::M ||
                        key->code == sf::Keyboard::Key::Escape)
                    {
                        gameState = GameState::MainMenu;
                    }

                    if (key->code == sf::Keyboard::Key::Q)
                    {
                        window.close();
                    }
                }
            }

            // MOUSE INPUT
            if (const auto* mouse =
                event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (mouse->button == sf::Mouse::Button::Left)
                {
                    sf::Vector2f mousePosition =
                        window.mapPixelToCoords(mouse->position);

                    // MAIN MENU
                    if (gameState == GameState::MainMenu)
                    {
                        if (playButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                        {
                            resetGame();
                            gameState = GameState::Playing;
                        }

                        if (easyButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                            setDifficulty(0);

                        if (normalButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                            setDifficulty(1);

                        if (hardButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                            setDifficulty(2);

                        if (impossibleButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                            setDifficulty(3);

                        if (shortMatchButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                            winningScore = 5;

                        if (standardMatchButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                            winningScore = 10;

                        if (longMatchButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                            winningScore = 15;

                        if (exitButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                            window.close();
                    }

                    // PAUSE MENU
                    else if (gameState == GameState::Paused)
                    {
                        if (resumeButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                        {
                            gameState = GameState::Playing;
                        }

                        if (restartButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                        {
                            resetGame();
                            gameState = GameState::Playing;
                        }

                        if (menuButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                        {
                            gameState = GameState::MainMenu;
                        }

                        if (quitButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                        {
                            window.close();
                        }
                    }

                    // GAME OVER MENU
                    else if (gameState == GameState::GameOver)
                    {
                        if (rematchButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                        {
                            resetGame();
                            gameState = GameState::Playing;
                        }

                        if (gameOverMenuButton.shape.getGlobalBounds()
                            .contains(mousePosition))
                        {
                            gameState = GameState::MainMenu;
                        }
                    }
                }
            }
        }

        // =====================================
        // GAMEPLAY
        // Only runs while Playing
        // =====================================

        if (gameState == GameState::Playing)
        {
            // PLAYER MOVEMENT

            if (sf::Keyboard::isKeyPressed(
                sf::Keyboard::Key::W) ||
                sf::Keyboard::isKeyPressed(
                sf::Keyboard::Key::Up))
            {
                player.move({
                    0.f,
                    -playerSpeed * deltaTime
                });
            }

            if (sf::Keyboard::isKeyPressed(
                sf::Keyboard::Key::S) ||
                sf::Keyboard::isKeyPressed(
                sf::Keyboard::Key::Down))
            {
                player.move({
                    0.f,
                    playerSpeed * deltaTime
                });
            }

            // Player boundaries

            sf::Vector2f playerPosition =
                player.getPosition();

            if (playerPosition.y < 0.f)
                player.setPosition({30.f, 0.f});

            if (playerPosition.y + 100.f > 600.f)
                player.setPosition({30.f, 500.f});

            // =================================
            // COMPUTER AI
            // =================================

            aiTimer += deltaTime;

            if (aiTimer >= aiReactionDelay)
            {
                aiTimer = 0.f;

                aiTargetY = ball.getPosition().y;

                if (aiError > 0.f)
                {
                    std::uniform_real_distribution<float>
                        distribution(-aiError, aiError);

                    aiTargetY += distribution(generator);
                }

                aiTargetY = std::clamp(
                    aiTargetY,
                    50.f,
                    550.f
                );
            }

            float computerCenter =
                computer.getPosition().y + 50.f;

            float difference =
                aiTargetY - computerCenter;

            if (std::abs(difference) > 3.f)
            {
                float movement =
                    aiSpeed * deltaTime;

                if (std::abs(difference) < movement)
                    movement = std::abs(difference);

                if (difference > 0.f)
                    computer.move({0.f, movement});
                else
                    computer.move({0.f, -movement});
            }

            // Computer boundaries

            sf::Vector2f computerPosition =
                computer.getPosition();

            if (computerPosition.y < 0.f)
                computer.setPosition({755.f, 0.f});

            if (computerPosition.y + 100.f > 600.f)
                computer.setPosition({755.f, 500.f});

            // =================================
            // BALL PHYSICS
            // =================================

            ball.move(ballVelocity * deltaTime);

            // Leave a short glowing trail behind the ball.
            trailTimer += deltaTime;
            if (trailTimer >= 0.025f)
            {
                trailTimer = 0.f;
                ballTrail.push_back({ball.getPosition(), 0.22f});
            }

            sf::Vector2f ballPosition =
                ball.getPosition();

            // Top wall

            if (ballPosition.y - ballRadius <= 0.f)
            {
                ball.setPosition({
                    ballPosition.x,
                    ballRadius
                });

                ballVelocity.y =
                    std::abs(ballVelocity.y);

                wallSound.play();
                spawnParticles(ball.getPosition(), sf::Color(80, 190, 255), 9);
                screenFlashTimer = 0.07f;
            }

            // Bottom wall

            if (ballPosition.y + ballRadius >= 600.f)
            {
                ball.setPosition({
                    ballPosition.x,
                    600.f - ballRadius
                });

                ballVelocity.y =
                    -std::abs(ballVelocity.y);

                wallSound.play();
                spawnParticles(ball.getPosition(), sf::Color(80, 190, 255), 9);
                screenFlashTimer = 0.07f;
            }

            // Player collision

            if (ballVelocity.x < 0.f &&
                ball.getGlobalBounds().findIntersection(
                    player.getGlobalBounds()))
            {
                ball.setPosition({
                    55.f + ballRadius,
                    ballPosition.y
                });

                ballVelocity.x =
                    std::abs(ballVelocity.x);

                paddleSound.play();
                spawnParticles(ball.getPosition(), sf::Color(100, 255, 150), 13);
                screenFlashTimer = 0.09f;
            }

            // Computer collision

            if (ballVelocity.x > 0.f &&
                ball.getGlobalBounds().findIntersection(
                    computer.getGlobalBounds()))
            {
                ball.setPosition({
                    755.f - ballRadius,
                    ballPosition.y
                });

                ballVelocity.x =
                    -std::abs(ballVelocity.x);

                paddleSound.play();
                spawnParticles(ball.getPosition(), sf::Color(255, 190, 80), 13);
                screenFlashTimer = 0.09f;
            }

            // =================================
            // SCORING AND MATCH WIN CONDITIONS
            // =================================

            // Player scores when the ball passes the computer.
            if (ballPosition.x - ballRadius > 800.f)
            {
                playerPoints++;
                spawnParticles({400.f, 300.f}, sf::Color(100, 255, 150), 24);
                screenFlashTimer = 0.16f;

                playerScore.setString(
                    std::to_string(playerPoints)
                );

                if (playerPoints >= winningScore)
                {
                    winnerName = "PLAYER WINS!";
                    winnerText.setString(winnerName);
                    victorySound.play();

                    finalScoreText.setString(
                        std::to_string(playerPoints) + " - " +
                        std::to_string(computerPoints)
                    );

                    gameState = GameState::GameOver;
                }
                else
                {
                    serveDirection = 1.f;
                    resetBall();
                }
            }

            // Computer scores when the ball passes the player.
            if (ballPosition.x + ballRadius < 0.f)
            {
                computerPoints++;
                spawnParticles({400.f, 300.f}, sf::Color(255, 110, 110), 24);
                screenFlashTimer = 0.16f;

                computerScore.setString(
                    std::to_string(computerPoints)
                );

                if (computerPoints >= winningScore)
                {
                    winnerName = "COMPUTER WINS!";
                    winnerText.setString(winnerName);
                    victorySound.play();

                    finalScoreText.setString(
                        std::to_string(playerPoints) + " - " +
                        std::to_string(computerPoints)
                    );

                    gameState = GameState::GameOver;
                }
                else
                {
                    serveDirection = -1.f;
                    resetBall();
                }
            }
        }

        // =====================================
        // DRAWING
        // =====================================

        window.clear(sf::Color::Black);

        // =================================
        // MAIN MENU SCREEN
        // =================================

        if (gameState == GameState::MainMenu)
        {
            window.draw(title);
            window.draw(subtitle);
            window.draw(difficultyLabel);

            drawButton(playButton);

            drawButton(easyButton, selectedDifficulty == 0);
            drawButton(normalButton, selectedDifficulty == 1);
            drawButton(hardButton, selectedDifficulty == 2);
            drawButton(impossibleButton, selectedDifficulty == 3);

            window.draw(matchLengthLabel);

            drawButton(shortMatchButton, winningScore == 5);
            drawButton(standardMatchButton, winningScore == 10);
            drawButton(longMatchButton, winningScore == 15);

            drawButton(exitButton);

            sf::Text instructions(
                font,
                "1-4: Difficulty     ENTER: Play     ESC: Exit",
                16
            );

            instructions.setPosition({180.f, 555.f});
            window.draw(instructions);
        }

        // =================================
        // GAME SCREEN
        // =================================

        if (gameState == GameState::Playing ||
            gameState == GameState::Paused ||
            gameState == GameState::GameOver)
        {
            // Centre divider

            for (int y = 0; y < 600; y += 35)
            {
                divider.setPosition({
                    398.f,
                    static_cast<float>(y)
                });

                window.draw(divider);
            }

            // Soft paddle glow: draw larger translucent paddles first.
            sf::RectangleShape playerGlow({25.f, 110.f});
            playerGlow.setPosition({25.f, player.getPosition().y - 5.f});
            playerGlow.setFillColor(sf::Color(60, 220, 140, 65));
            window.draw(playerGlow);

            sf::RectangleShape computerGlow({25.f, 110.f});
            computerGlow.setPosition({750.f, computer.getPosition().y - 5.f});
            computerGlow.setFillColor(sf::Color(255, 150, 60, 65));
            window.draw(computerGlow);

            // Draw fading ball trail behind the ball.
            for (const auto& dot : ballTrail)
            {
                sf::CircleShape trailCircle(ballRadius * 0.75f);
                trailCircle.setOrigin({ballRadius * 0.75f, ballRadius * 0.75f});
                trailCircle.setPosition(dot.position);
                float alphaRatio = std::clamp(dot.lifetime / 0.22f, 0.f, 1.f);
                trailCircle.setFillColor(sf::Color(
                    100, 190, 255,
                    static_cast<std::uint8_t>(150.f * alphaRatio)));
                window.draw(trailCircle);
            }

            window.draw(player);
            window.draw(computer);
            window.draw(ball);

            // Draw collision and scoring particles.
            for (const auto& particle : particles)
                window.draw(particle.shape);

            window.draw(playerScore);
            window.draw(computerScore);

            // Brief white-blue flash after a collision or score.
            if (screenFlashTimer > 0.f && gameState == GameState::Playing)
            {
                sf::RectangleShape flash({800.f, 600.f});
                float alphaRatio = screenFlashTimer / 0.16f;
                flash.setFillColor(sf::Color(
                    100, 180, 255,
                    static_cast<std::uint8_t>(45.f * alphaRatio)));
                window.draw(flash);
            }
        }

        // =================================
        // PAUSE MENU SCREEN
        // =================================

        if (gameState == GameState::Paused)
        {
            // Dark overlay

            sf::RectangleShape overlay({800.f, 600.f});

            overlay.setFillColor(
                sf::Color(0, 0, 0, 190)
            );

            window.draw(overlay);

            window.draw(pauseTitle);

            drawButton(resumeButton);
            drawButton(restartButton);
            drawButton(menuButton);
            drawButton(quitButton);

            sf::Text controls(
                font,
                "ESC: Resume   R: Restart   M: Main Menu   Q: Quit",
                16
            );

            controls.setPosition({160.f, 525.f});
            window.draw(controls);
        }

        // =====================================
        // GAME OVER SCREEN
        // =====================================

        if (gameState == GameState::GameOver)
        {
            sf::RectangleShape overlay({800.f, 600.f});
            overlay.setFillColor(sf::Color(0, 0, 0, 205));
            window.draw(overlay);

            window.draw(gameOverTitle);
            window.draw(winnerText);
            window.draw(finalScoreText);

            drawButton(rematchButton);
            drawButton(gameOverMenuButton);

            sf::Text controls(
                font,
                "ENTER / R: Rematch    M / ESC: Main Menu    Q: Quit",
                16
            );

            controls.setPosition({155.f, 510.f});
            window.draw(controls);
        }

        window.display();
    }

    return 0;
}
