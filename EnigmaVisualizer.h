#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "EnigmaMachine.h"
#include "EnigmaKey.h"

class EnigmaVisualizer {
public:
    EnigmaVisualizer(const EnigmaKey& initialKey);
    void Run();

private:
    sf::Vector2f baseSize = sf::Vector2f(1400.f, 900.f);  // Базовый размер для пропорций
    float scale = 1.0f;  // Текущий масштаб (обновляется в UpdateLayout)


    
    sf::RenderWindow window;
    EnigmaMachine machine;
    sf::Font font;

    std::string inputText;
    std::string encryptedText;

    struct Lamp {
        sf::CircleShape shape;
        sf::Text label;
        bool selected = false;
        bool connected = false;
    };

    Lamp lamps[26];
    sf::RectangleShape rotorDisplays[3];
    sf::Text rotorLabels[3];
    sf::Text rotorValues[3];
    sf::Text infoText;
    sf::Text inputDisplay;
    sf::Text outputDisplay;
    sf::Text plugboardInfo;
    sf::Text helpText;

    // Mode display
    sf::RectangleShape modeBackground;
    sf::Text modeText;

    // Plugboard editor
    sf::VertexArray plugLines;
    std::vector<std::pair<char, char>> plugConnections;
    char firstSelected = 0;
    bool isSelecting = false;

    // Animation
    sf::Clock animationClock;
    sf::Time lastKeyPressTime;
    float glowEffect = 0.0f;
    bool isGlowing = false;
    char glowingLamp = 0;
    char lastInputChar = 0;
    char lastOutputChar = 0;

    // States
    enum class Mode { ENCRYPTING, EDITING_PLUGBOARD };
    Mode currentMode = Mode::ENCRYPTING;

    // Key states
    bool key1Pressed = false;
    bool key2Pressed = false;

    // Window size
    sf::Vector2u windowSize;

    // Methods
    void InitializeGraphics();
    void LoadFont();
    void SetupLamps();
    void SetupRotors();
    void SetupUI();
    void UpdateModeText();
    void UpdateRotorDisplay();
    void UpdateLamps();
    void UpdatePlugboardLines();
    void DrawRotorAnimation();  // НОВЫЙ МЕТОД ДЛЯ АНИМАЦИИ
    void DrawGlowEffect();
    void ProcessInput(char inputChar);
    void HandleMouseClick(const sf::Vector2f& mousePos);
    void HandleKeyPress(sf::Keyboard::Key key);
    void HandleKeyRelease(sf::Keyboard::Key key);
    void AddPlugConnection(char a, char b);
    void RemovePlugConnection(char letter);
    void ClearAllConnections();
    void DrawBackground();
    void CreateSparkEffect(const sf::Vector2f& position);
    void UpdateLayout();  // Новая функция для обновления позиций
};