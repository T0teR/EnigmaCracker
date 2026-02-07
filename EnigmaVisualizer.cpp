#include "EnigmaVisualizer.h"
#include <iostream>
#include <cctype>
#include <algorithm>
#include <sstream>
#include <random>

EnigmaVisualizer::EnigmaVisualizer(const EnigmaKey& initialKey)
    : window(sf::VideoMode(1280, 800), "Enigma M3 - Interactive Visualizer", sf::Style::Default)  
    , machine(initialKey)
    , plugLines(sf::Lines)
    , windowSize(1280, 800)  // синхронизируем
{
    window.setFramerateLimit(60);

    LoadFont();
    InitializeGraphics();           //  текущая инициализация (цвета, строки и т.д.)
    UpdateLayout();                 //  сразу пересчитываем под текущий размер

    lastKeyPressTime = animationClock.getElapsedTime();
}

void EnigmaVisualizer::InitializeGraphics() {
    window.setFramerateLimit(60);

    LoadFont();
    SetupLamps();
    SetupRotors();
    SetupUI();

    // Инициализируем подключения из начального ключа
    EnigmaKey key = machine.GetKey();
    plugConnections = key.plugboard;
    UpdatePlugboardLines();

    // Обновляем начальное состояние
    UpdateRotorDisplay();
    UpdateLamps();
}

void EnigmaVisualizer::LoadFont() {
    const char* fontPaths[] = {
        "C:\\Windows\\Fonts\\arial.ttf",
        "C:\\Windows\\Fonts\\consola.ttf",
        "C:\\Windows\\Fonts\\cour.ttf",
        "C:\\Windows\\Fonts\\times.ttf",
        nullptr
    };

    for (int i = 0; fontPaths[i] != nullptr; i++) {
        if (font.loadFromFile(fontPaths[i])) {
            return;
        }
    }
}

void EnigmaVisualizer::SetupLamps() {
    float startX = 100.0f;
    float startY = 500.0f;
    float spacingX = 75.0f;
    float spacingY = 75.0f;

    for (int i = 0; i < 26; ++i) {
        lamps[i].shape.setRadius(28.0f);
        lamps[i].shape.setFillColor(sf::Color(40, 40, 70));
        lamps[i].shape.setOutlineColor(sf::Color(120, 120, 180));
        lamps[i].shape.setOutlineThickness(2.0f);

        lamps[i].label.setFont(font);
        lamps[i].label.setString(std::string(1, 'A' + i));
        lamps[i].label.setCharacterSize(24);
        lamps[i].label.setFillColor(sf::Color(220, 220, 240));

        sf::FloatRect bounds = lamps[i].label.getLocalBounds();
        lamps[i].label.setOrigin(bounds.width / 2, bounds.height / 2);

        lamps[i].selected = false;
        lamps[i].connected = false;
    }
}

void EnigmaVisualizer::SetupRotors() {
    float rotorX = 200.0f;
    float rotorY = 100.0f;
    float rotorSpacing = 300.0f;

    for (int i = 0; i < 3; ++i) {
        // Дисплей ротора
        rotorDisplays[i].setFillColor(sf::Color(35, 35, 60));
        rotorDisplays[i].setOutlineColor(sf::Color(100, 150, 200));
        rotorDisplays[i].setOutlineThickness(3.0f);

        // Метка ротора
        rotorLabels[i].setFont(font);
        rotorLabels[i].setString("ROTOR " + std::to_string(i + 1));
        rotorLabels[i].setCharacterSize(20);
        rotorLabels[i].setFillColor(sf::Color(180, 200, 255));


        // Значение ротора
        rotorValues[i].setFont(font);
        rotorValues[i].setCharacterSize(70);
        rotorValues[i].setFillColor(sf::Color(100, 200, 255));
        rotorValues[i].setStyle(sf::Text::Bold);

        rotorValues[i].setString("A");
        sf::FloatRect bounds = rotorValues[i].getLocalBounds();
        rotorValues[i].setOrigin(bounds.width / 2, bounds.height / 2);

    }
}

void EnigmaVisualizer::SetupUI() {
    // Информационный текст
    infoText.setFont(font);
    infoText.setString("ENIGMA M3 - INTERACTIVE VISUALIZER");
    infoText.setCharacterSize(28);
    infoText.setFillColor(sf::Color(255, 200, 100));

    // Дисплей ввода
    inputDisplay.setFont(font);
    inputDisplay.setCharacterSize(24);
    inputDisplay.setFillColor(sf::Color(100, 255, 100));
    inputDisplay.setString("Input: ");

    // Дисплей вывода
    outputDisplay.setFont(font);
    outputDisplay.setCharacterSize(24);
    outputDisplay.setFillColor(sf::Color(255, 255, 100));
    outputDisplay.setString("Output: ");

    // Информация о plugboard
    plugboardInfo.setFont(font);
    plugboardInfo.setCharacterSize(22);
    plugboardInfo.setFillColor(sf::Color(255, 150, 150));

    // Текст помощи
    helpText.setFont(font);
    helpText.setCharacterSize(18);
    helpText.setFillColor(sf::Color(180, 220, 255));
    helpText.setString(
        "CONTROLS: [1] Encrypt | [2] Plugboard Edit | [C] Clear | [ESC] Exit | [F11] Toggle Fullscreen\n"
        "Drag window edges to resize | Click letters to create/remove connections"
    );

    // Режим - в правом верхнем углу
    modeBackground.setFillColor(sf::Color(30, 30, 50, 220));
    modeBackground.setOutlineColor(sf::Color(100, 150, 200));
    modeBackground.setOutlineThickness(2.0f);

    modeText.setFont(font);
    modeText.setCharacterSize(20);

    UpdateModeText();
}



void EnigmaVisualizer::UpdateLayout()
{
    // Текущий размер окна
    float w = static_cast<float>(window.getSize().x);
    float h = static_cast<float>(window.getSize().y);

    // Базовый дизайн был рассчитан под ~1400×900 → считаем масштаб
    const float baseW = 1400.f;
    const float baseH = 900.f;
    float scale = std::min(w / baseW, h / baseH);   // uniform scale — сохраняем пропорции

    // Минимальный масштаб, чтобы текст не стал совсем мелким
    if (scale < 0.55f) scale = 0.55f;


    // Лампочки (plugboard)

    float lampRadius = 28.f * scale;
    float lampSpacingX = 75.f * scale;
    float lampSpacingY = 75.f * scale;
    float lampStartX = (w - 13 * lampSpacingX + lampSpacingX) / 2.f;  // центрируем по горизонтали
    float lampStartY = h * 0.58f;   // ~58% высоты окна от верха

    for (int i = 0; i < 26; ++i)
    {
        float x = lampStartX + (i % 13) * lampSpacingX;
        float y = lampStartY + (i / 13) * lampSpacingY;

        lamps[i].shape.setRadius(lampRadius);
        lamps[i].shape.setPosition(x - lampRadius, y - lampRadius);  // центр в (x,y)

        lamps[i].label.setCharacterSize(static_cast<unsigned>(24 * scale));
        sf::FloatRect lb = lamps[i].label.getLocalBounds();
        lamps[i].label.setOrigin(lb.width / 2, lb.height / 2);
        lamps[i].label.setPosition(x, y - 3 * scale);
    }

    // Роторы

    float rotorSizeW = 180.f * scale;
    float rotorSizeH = 160.f * scale;
    float rotorSpacing = 300.f * scale;
    float rotorsTotalW = 3 * rotorSizeW + 2 * (rotorSpacing - rotorSizeW);
    float rotorsStartX = (w - rotorsTotalW) / 2.f;

    float rotorsY = h * 0.12f;   // ~12% от верха

    for (int i = 0; i < 3; ++i)
    {
        float x = rotorsStartX + i * rotorSpacing;

        rotorDisplays[i].setSize({ rotorSizeW, rotorSizeH });
        rotorDisplays[i].setPosition(x, rotorsY);
        rotorDisplays[i].setOutlineThickness(3.f * scale);

        rotorLabels[i].setCharacterSize(static_cast<unsigned>(20 * scale));
        rotorLabels[i].setPosition(x + 10 * scale, rotorsY - 28 * scale);

        rotorValues[i].setCharacterSize(static_cast<unsigned>(70 * scale));
        sf::FloatRect vb = rotorValues[i].getLocalBounds();
        rotorValues[i].setOrigin(vb.width / 2, vb.height / 2);
        rotorValues[i].setPosition(x + rotorSizeW / 2, rotorsY + rotorSizeH / 2);
    }


    // Текстовые элементы

    float textScale = scale * 1.1f;  

    infoText.setCharacterSize(static_cast<unsigned>(28 * textScale));
    infoText.setPosition(w * 0.5f - infoText.getLocalBounds().width / 2, h * 0.02f);

    inputDisplay.setCharacterSize(static_cast<unsigned>(24 * scale));
    inputDisplay.setPosition(w * 0.07f, h * 0.38f);

    outputDisplay.setCharacterSize(static_cast<unsigned>(24 * scale));
    outputDisplay.setPosition(w * 0.07f, h * 0.42f);

    plugboardInfo.setCharacterSize(static_cast<unsigned>(22 * scale));
    plugboardInfo.setPosition(w * 0.07f, h * 0.48f);

    helpText.setCharacterSize(static_cast<unsigned>(16 * scale));
    helpText.setPosition(w * 0.07f, h - 60 * scale);

    // Mode панель — справа сверху
    float modeW = 340.f * scale;
    float modeH = 80.f * scale;
    modeBackground.setSize({ modeW, modeH });
    modeBackground.setPosition(w - modeW - 30 * scale, 20 * scale);
    modeBackground.setOutlineThickness(2.f * scale);

    modeText.setCharacterSize(static_cast<unsigned>(20 * scale));
    modeText.setPosition(modeBackground.getPosition().x + 16 * scale,
        modeBackground.getPosition().y + 12 * scale);

    // Обновляем линии и лампы после изменения позиций
    UpdatePlugboardLines();
    UpdateLamps();
    UpdateRotorDisplay();
    UpdateModeText();
}


void EnigmaVisualizer::UpdateModeText() {
    if (currentMode == Mode::ENCRYPTING) {
        modeText.setString("MODE: ENCRYPTING\nPress 2 for Plugboard");
        modeText.setFillColor(sf::Color(100, 255, 100));
        modeBackground.setOutlineColor(sf::Color(80, 120, 80));
        plugboardInfo.setString("Mode: Encrypting - Type letters");
    }
    else {
        modeText.setString("MODE: PLUGBOARD EDIT\nPress 1 for Encrypt");
        modeText.setFillColor(sf::Color(255, 150, 150));
        modeBackground.setOutlineColor(sf::Color(120, 80, 80));
        plugboardInfo.setString("Mode: Plugboard Edit - Click letters");
    }
}

void EnigmaVisualizer::UpdateRotorDisplay() {
    EnigmaKey currentKey;
    machine.GetCurrentState(currentKey);

    for (int i = 0; i < 3; ++i) {
        rotorValues[i].setString(std::string(1, currentKey.pos[i]));

        sf::FloatRect bounds = rotorValues[i].getLocalBounds();
        rotorValues[i].setOrigin(bounds.width / 2, bounds.height / 2);
    }
}

void EnigmaVisualizer::UpdateLamps() {
    for (int i = 0; i < 26; ++i) {
        char letter = 'A' + i;
        bool isConnected = false;

        // Проверяем подключения
        for (const auto& conn : plugConnections) {
            if (conn.first == letter || conn.second == letter) {
                isConnected = true;
                break;
            }
        }

        // Устанавливаем цвет
        if (lamps[i].selected) {
            lamps[i].shape.setFillColor(sf::Color(255, 100, 100));
        }
        else if (isConnected) {
            lamps[i].shape.setFillColor(sf::Color(150, 100, 200));
        }
        else if (letter == glowingLamp && isGlowing) {
            float intensity = 150 + 105 * glowEffect;
            lamps[i].shape.setFillColor(sf::Color(intensity, intensity, 50));
        }
        else {
            lamps[i].shape.setFillColor(sf::Color(40, 40, 70));
        }

        lamps[i].connected = isConnected;
    }
}

void EnigmaVisualizer::UpdatePlugboardLines() {
    plugLines.clear();

    for (const auto& connection : plugConnections) {
        char a = std::toupper(connection.first);
        char b = std::toupper(connection.second);

        int idxA = a - 'A';
        int idxB = b - 'A';

        if (idxA >= 0 && idxA < 26 && idxB >= 0 && idxB < 26) {
            sf::Vector2f centerA(
                lamps[idxA].shape.getPosition().x + lamps[idxA].shape.getRadius(),
                lamps[idxA].shape.getPosition().y + lamps[idxA].shape.getRadius()
            );

            sf::Vector2f centerB(
                lamps[idxB].shape.getPosition().x + lamps[idxB].shape.getRadius(),
                lamps[idxB].shape.getPosition().y + lamps[idxB].shape.getRadius()
            );

            plugLines.append(sf::Vertex(centerA, sf::Color(255, 50, 50)));
            plugLines.append(sf::Vertex(centerB, sf::Color(255, 50, 50)));
        }
    }
}

// ИСПРАВЛЕННЫЙ МЕТОД ДЛЯ АНИМАЦИИ РОТОРОВ
void EnigmaVisualizer::DrawRotorAnimation() {
    static float rotationAngle = 0.0f;
    rotationAngle += 0.5f;
    if (rotationAngle > 360.0f) rotationAngle -= 360.0f;

    for (int i = 0; i < 3; ++i) {
        // Создаем эффект вращения вокруг ротора
        float glowRadius = rotorDisplays[i].getSize().x / 2 * 1.2f;
        sf::CircleShape rotorGlow(glowRadius);
        rotorGlow.setPosition(rotorDisplays[i].getPosition());
        rotorGlow.setFillColor(sf::Color(100, 200, 255, 30));
        rotorGlow.setOrigin(glowRadius, glowRadius);
        rotorGlow.move(rotorDisplays[i].getSize().x / 2, rotorDisplays[i].getSize().y / 2);
        rotorGlow.rotate(rotationAngle + i * 120.0f);
        window.draw(rotorGlow);

        // Эффект свечения текущей позиции : используем sf::CircleShape
        if (isGlowing && glowEffect > 0.5f) {
            float glowSize = rotorDisplays[i].getSize().x / 3;
            sf::CircleShape positionGlow(glowSize);
            positionGlow.setPosition(rotorValues[i].getPosition());
            positionGlow.setFillColor(sf::Color(255, 255, 100, static_cast<sf::Uint8>(100 * glowEffect)));
            positionGlow.setOrigin(glowSize, glowSize);
            window.draw(positionGlow);
        }
    }
}

void EnigmaVisualizer::DrawGlowEffect() {
    if (!isGlowing || glowingLamp == 0) return;

    int lampIndex = glowingLamp - 'A';
    if (lampIndex < 0 || lampIndex >= 26) return;

    sf::Vector2f center = lamps[lampIndex].shape.getPosition() +
        sf::Vector2f(lamps[lampIndex].shape.getRadius(),
            lamps[lampIndex].shape.getRadius());

    for (int i = 0; i < 3; ++i) {
        float radius = lamps[lampIndex].shape.getRadius() * (1.5f + i * 0.5f * glowEffect);
        sf::CircleShape glow(radius);
        glow.setPosition(center - sf::Vector2f(radius, radius));
        glow.setFillColor(sf::Color(255, 255, 100, 50 * (1.0f - glowEffect * i / 3.0f)));
        window.draw(glow);
    }
}

void EnigmaVisualizer::ProcessInput(char inputChar) {
    if (!std::isalpha(inputChar)) {
        return;
    }

    inputChar = std::toupper(inputChar);
    lastInputChar = inputChar;

    // Активируем анимацию
    glowingLamp = inputChar;
    isGlowing = true;
    glowEffect = 1.0f;
    lastKeyPressTime = animationClock.getElapsedTime();

    // Шифруем букву
    char encryptedChar = machine.EncryptSingleChar(inputChar);
    lastOutputChar = encryptedChar;

    // Добавляем к строкам
    inputText += inputChar;
    encryptedText += encryptedChar;

    // Ограничиваем длину
    if (inputText.length() > 50) {
        inputText = inputText.substr(inputText.length() - 50);
        encryptedText = encryptedText.substr(encryptedText.length() - 50);
    }

    inputDisplay.setString("Input:  " + inputText);
    outputDisplay.setString("Output: " + encryptedText);

    // Обновляем роторы
    UpdateRotorDisplay();
    UpdateLamps();
}

void EnigmaVisualizer::HandleMouseClick(const sf::Vector2f& mousePos) {
    if (currentMode != Mode::EDITING_PLUGBOARD) {
        currentMode = Mode::EDITING_PLUGBOARD;
        UpdateModeText();
    }

    for (int i = 0; i < 26; ++i) {
        if (lamps[i].shape.getGlobalBounds().contains(mousePos)) {
            char clickedLetter = 'A' + i;

            if (isSelecting) {
                if (firstSelected != clickedLetter) {
                    AddPlugConnection(firstSelected, clickedLetter);
                }
                isSelecting = false;
                lamps[firstSelected - 'A'].selected = false;
                firstSelected = 0;
            }
            else {
                bool isConnected = false;
                for (const auto& conn : plugConnections) {
                    if (conn.first == clickedLetter || conn.second == clickedLetter) {
                        RemovePlugConnection(clickedLetter);
                        isConnected = true;
                        break;
                    }
                }

                if (!isConnected) {
                    firstSelected = clickedLetter;
                    isSelecting = true;
                    lamps[i].selected = true;
                }
            }

            UpdateLamps();
            UpdatePlugboardLines();

            // Обновляем информацию
            std::stringstream ss;
            ss << "Plugboard: ";
            for (const auto& conn : plugConnections) {
                ss << conn.first << conn.second << " ";
            }
            plugboardInfo.setString(ss.str());

            break;
        }
    }
}

void EnigmaVisualizer::HandleKeyPress(sf::Keyboard::Key key) {
    switch (key) {
    case sf::Keyboard::Num1:
    case sf::Keyboard::Numpad1:
        if (!key1Pressed) {
            currentMode = Mode::ENCRYPTING;
            UpdateModeText();
            key1Pressed = true;
        }
        break;

    case sf::Keyboard::Num2:
    case sf::Keyboard::Numpad2:
        if (!key2Pressed) {
            currentMode = Mode::EDITING_PLUGBOARD;
            UpdateModeText();
            key2Pressed = true;
        }
        break;

    case sf::Keyboard::C:
        ClearAllConnections();
        break;

    case sf::Keyboard::Escape:
        window.close();
        break;

    case sf::Keyboard::F11: {
        static bool isFullscreen = false;
        static sf::Vector2u previousSize = window.getSize();

        if (!isFullscreen) {
            // Сохраняем текущий размер
            previousSize = window.getSize();
            // Переходим в полноэкранный режим
            window.create(sf::VideoMode::getDesktopMode(), "Enigma M3 - Interactive Visualizer",
                sf::Style::Fullscreen);
            isFullscreen = true;
            windowSize = window.getSize();
        }
        else {
            // Возвращаемся к обычному режиму
            window.create(sf::VideoMode(previousSize.x, previousSize.y),
                "Enigma M3 - Interactive Visualizer",
                sf::Style::Default);
            isFullscreen = false;
            windowSize = previousSize;
        }

        window.setFramerateLimit(60);
        window.setSize(windowSize);
        break;
    }

    default:
        break;
    }
}

void EnigmaVisualizer::HandleKeyRelease(sf::Keyboard::Key key) {
    switch (key) {
    case sf::Keyboard::Num1:
    case sf::Keyboard::Numpad1:
        key1Pressed = false;
        break;

    case sf::Keyboard::Num2:
    case sf::Keyboard::Numpad2:
        key2Pressed = false;
        break;

    default:
        break;
    }
}

void EnigmaVisualizer::AddPlugConnection(char a, char b) {
    // Проверяем существование
    for (const auto& conn : plugConnections) {
        if ((conn.first == a && conn.second == b) ||
            (conn.first == b && conn.second == a)) {
            return;
        }

        // Если буква уже подключена, удаляем старое соединение
        if (conn.first == a || conn.second == a ||
            conn.first == b || conn.second == b) {
            RemovePlugConnection(a);
            RemovePlugConnection(b);
            break;
        }
    }

    // Добавляем новое соединение
    plugConnections.push_back({ a, b });

    // Обновляем машину Enigma
    EnigmaKey newKey = machine.GetKey();
    newKey.plugboard = plugConnections;
    machine.ClearPlugs();
    for (const auto& conn : plugConnections) {
        machine.AddPlug(conn.first, conn.second);
    }

    // Эффект искры
    CreateSparkEffect(lamps[a - 'A'].shape.getPosition());
    CreateSparkEffect(lamps[b - 'A'].shape.getPosition());
}

void EnigmaVisualizer::RemovePlugConnection(char letter) {
    for (auto it = plugConnections.begin(); it != plugConnections.end(); ) {
        if (it->first == letter || it->second == letter) {
            it = plugConnections.erase(it);
        }
        else {
            ++it;
        }
    }

    // Обновляем машину Enigma
    EnigmaKey newKey = machine.GetKey();
    newKey.plugboard = plugConnections;
    machine.ClearPlugs();
    for (const auto& conn : plugConnections) {
        machine.AddPlug(conn.first, conn.second);
    }
}

void EnigmaVisualizer::ClearAllConnections() {
    plugConnections.clear();
    machine.ClearPlugs();

    for (int i = 0; i < 26; ++i) {
        lamps[i].selected = false;
        lamps[i].connected = false;
    }

    isSelecting = false;
    firstSelected = 0;

    plugboardInfo.setString("Plugboard: All connections cleared");
    UpdateLamps();
    UpdatePlugboardLines();
}

void EnigmaVisualizer::DrawBackground() {
    // Градиентный фон
    sf::VertexArray gradient(sf::Quads, 4);
    gradient[0].position = sf::Vector2f(0, 0);
    gradient[0].color = sf::Color(15, 15, 40);
    gradient[1].position = sf::Vector2f(window.getSize().x, 0);
    gradient[1].color = sf::Color(25, 25, 60);
    gradient[2].position = sf::Vector2f(window.getSize().x, window.getSize().y);
    gradient[2].color = sf::Color(35, 35, 80);
    gradient[3].position = sf::Vector2f(0, window.getSize().y);
    gradient[3].color = sf::Color(20, 20, 50);
    window.draw(gradient);

    // Сетка
    sf::VertexArray grid(sf::Lines);
    for (int x = 0; x < static_cast<int>(window.getSize().x); x += 50) {
        grid.append(sf::Vertex(sf::Vector2f(static_cast<float>(x), 0), sf::Color(40, 40, 80, 30)));
        grid.append(sf::Vertex(sf::Vector2f(static_cast<float>(x), window.getSize().y), sf::Color(40, 40, 80, 30)));
    }
    for (int y = 0; y < static_cast<int>(window.getSize().y); y += 50) {
        grid.append(sf::Vertex(sf::Vector2f(0, static_cast<float>(y)), sf::Color(40, 40, 80, 30)));
        grid.append(sf::Vertex(sf::Vector2f(window.getSize().x, static_cast<float>(y)), sf::Color(40, 40, 80, 30)));
    }
    window.draw(grid);
}

void EnigmaVisualizer::CreateSparkEffect(const sf::Vector2f& position) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0, 6.28318530718);

    for (int i = 0; i < 10; ++i) {
        float angle = dis(gen);
        float distance = 10.0f + (rand() % 20);

        sf::Vector2f sparkPos = position + sf::Vector2f(
            cos(angle) * distance,
            sin(angle) * distance
        );

        sf::CircleShape spark(2.0f);
        spark.setPosition(sparkPos);
        spark.setFillColor(sf::Color(255, 200, 100));
        window.draw(spark);
    }
}

void EnigmaVisualizer::Run() {
    sf::Clock frameClock;
    sf::Clock rotorClock;

    std::cout << "\n=== ENIGMA INTERACTIVE VISUALIZER ===\n";
    std::cout << "Controls:\n";
    std::cout << "1 - Switch to Encryption mode\n";
    std::cout << "2 - Switch to Plugboard Editing mode\n";
    std::cout << "C - Clear all connections\n";
    std::cout << "ESC - Exit\n";
    std::cout << "F11 - Toggle fullscreen\n";
    std::cout << "Drag window edges to resize\n\n";

    while (window.isOpen()) {
        float deltaTime = frameClock.restart().asSeconds();
        float rotorTime = rotorClock.getElapsedTime().asSeconds();

        // Обновление анимации
        if (isGlowing) {
            glowEffect -= deltaTime * 2.0f;
            if (glowEffect <= 0.0f) {
                isGlowing = false;
                glowingLamp = 0;
                lastInputChar = 0;
                lastOutputChar = 0;
                UpdateLamps();
            }
        }

        // Обработка событий
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::Resized)
            {
                unsigned int newW = event.size.width;
                unsigned int newH = event.size.height;

                // Минимальный размер
                if (newW < 800) newW = 800;
                if (newH < 550) newH = 550;

                window.setSize({ newW, newH });
                windowSize = { newW, newH };

                // View на весь новый размер окна
                window.setView(sf::View(sf::FloatRect(0.f, 0.f, static_cast<float>(newW), static_cast<float>(newH))));

                UpdateLayout();   
            }

            if (event.type == sf::Event::MouseButtonPressed) {
                if (event.mouseButton.button == sf::Mouse::Left) {
                    sf::Vector2f mousePos(static_cast<float>(event.mouseButton.x),
                        static_cast<float>(event.mouseButton.y));
                    HandleMouseClick(mousePos);
                }
            }

            if (event.type == sf::Event::KeyPressed) {
                HandleKeyPress(event.key.code);
            }

            if (event.type == sf::Event::KeyReleased) {
                HandleKeyRelease(event.key.code);
            }

            if (event.type == sf::Event::TextEntered) {
                if (currentMode == Mode::ENCRYPTING && event.text.unicode < 128) {
                    char ch = static_cast<char>(event.text.unicode);
                    if (ch != '1' && ch != '2') {
                        ProcessInput(ch);
                    }
                }
            }
        }

        // Отрисовка
        window.clear(sf::Color(20, 20, 50));

        DrawBackground();
        DrawGlowEffect();
        DrawRotorAnimation();  // ДОБАВЛЯЕМ АНИМАЦИЮ РОТОРОВ

        // Отрисовка роторов
        for (int i = 0; i < 3; ++i) {
            window.draw(rotorDisplays[i]);
            window.draw(rotorValues[i]);
            window.draw(rotorLabels[i]);
        }

        // Отрисовка режима
        window.draw(modeBackground);
        window.draw(modeText);

        // Отрисовка лампочек
        for (int i = 0; i < 26; ++i) {
            window.draw(lamps[i].shape);
            window.draw(lamps[i].label);
        }

        // Отрисовка линий plugboard
        window.draw(plugLines);

        // Отрисовка UI текста
        window.draw(infoText);
        window.draw(inputDisplay);
        window.draw(outputDisplay);
        window.draw(plugboardInfo);
        window.draw(helpText);

        // Отображаем размер окна (для отладки)
        sf::Text sizeText;
        sizeText.setFont(font);
        sizeText.setCharacterSize(14);
        sizeText.setFillColor(sf::Color(150, 150, 150, 150));
        sizeText.setString("Size: " + std::to_string(windowSize.x) + "x" + std::to_string(windowSize.y) +
            " | Drag edges to resize");
        sizeText.setPosition(10, 10);
        window.draw(sizeText);

        window.display();

        sf::sleep(sf::milliseconds(10));
    }

    std::cout << "\n=== SESSION RESULTS ===\n";
    std::cout << "Input text:  " << inputText << "\n";
    std::cout << "Encrypted:   " << encryptedText << "\n";
    std::cout << "Plugboard connections: ";
    for (const auto& conn : plugConnections) {
        std::cout << conn.first << conn.second << " ";
    }
    std::cout << "\n========================\n";
}

