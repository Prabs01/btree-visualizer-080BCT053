#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <memory>
#include <optional>
#include <cmath>

const int MIN_DEGREE = 3;
const int NODE_WIDTH = 80;
const int NODE_HEIGHT = 40;
const float BASE_KEY_SPACING = 60.0f;
const float BASE_LEVEL_SPACING = 100.0f;

// Modern color palette
const sf::Color ORANGE(0xFF, 0x54, 0x00);        // #FF5400
const sf::Color DAVY_GRAY(0x50, 0x51, 0x4F);     // #50514F
const sf::Color DARK_BG(0x2A, 0x2B, 0x2E);       // Dark background
const sf::Color LIGHT_GRAY(0xE8, 0xE8, 0xE8);    // Light text
const sf::Color ORANGE_HOVER(0xFF, 0x6A, 0x1A);  // Lighter orange
const sf::Color ACCENT_DARK(0x35, 0x36, 0x34);   // Darker accent

class BTreeNode {
public:
    std::vector<int> keys;
    std::vector<std::shared_ptr<BTreeNode>> children;
    bool isLeaf;
    int t;

    BTreeNode(int degree, bool leaf) : t(degree), isLeaf(leaf) {}

    void insertNonFull(int key) {
        int i = keys.size() - 1;

        if (isLeaf) {
            keys.push_back(0);
            while (i >= 0 && keys[i] > key) {
                keys[i + 1] = keys[i];
                i--;
            }
            keys[i + 1] = key;
        } else {
            while (i >= 0 && keys[i] > key)
                i--;
            i++;

            if (children[i]->keys.size() == 2 * t - 1) {
                splitChild(i, children[i]);
                if (keys[i] < key)
                    i++;
            }
            children[i]->insertNonFull(key);
        }
    }

    void splitChild(int i, std::shared_ptr<BTreeNode> fullChild) {
        auto newChild = std::make_shared<BTreeNode>(fullChild->t, fullChild->isLeaf);
        
        int mid = t - 1;
        
        for (int j = 0; j < t - 1; j++)
            newChild->keys.push_back(fullChild->keys[j + t]);

        if (!fullChild->isLeaf) {
            for (int j = 0; j < t; j++)
                newChild->children.push_back(fullChild->children[j + t]);
            fullChild->children.resize(t);
        }

        int midKey = fullChild->keys[mid];
        fullChild->keys.resize(t - 1);

        children.insert(children.begin() + i + 1, newChild);
        keys.insert(keys.begin() + i, midKey);
    }
};

class BTree {
public:
    std::shared_ptr<BTreeNode> root;
    int t;

    BTree(int degree) : t(degree), root(nullptr) {}

    void insert(int key) {
        if (!root) {
            root = std::make_shared<BTreeNode>(t, true);
            root->keys.push_back(key);
        } else {
            if (root->keys.size() == 2 * t - 1) {
                auto newRoot = std::make_shared<BTreeNode>(t, false);
                newRoot->children.push_back(root);
                newRoot->splitChild(0, root);
                root = newRoot;
                
                int i = 0;
                if (newRoot->keys[0] < key)
                    i++;
                newRoot->children[i]->insertNonFull(key);
            } else {
                root->insertNonFull(key);
            }
        }
    }
};

class BTreeVisualizer {
private:
    BTree tree;
    sf::RenderWindow window;
    sf::Font font;
    std::string inputBuffer;
    std::vector<int> insertedKeys;
    
    // Camera/view controls
    float viewOffsetX = 0.0f;
    float viewOffsetY = 0.0f;
    float zoomLevel = 1.0f;
    bool isDragging = false;
    sf::Vector2i lastMousePos;
    
    // Animation
    float pulseTime = 0.0f;
    sf::Clock clock;

    struct NodePosition {
        float x, y;
        int depth;
    };
    
    struct TreeBounds {
        float minX, maxX, minY, maxY;
    };

    int getTreeDepth(std::shared_ptr<BTreeNode> node) {
        if (!node) return 0;
        if (node->isLeaf) return 1;
        
        int maxDepth = 0;
        for (const auto& child : node->children) {
            maxDepth = std::max(maxDepth, getTreeDepth(child));
        }
        return maxDepth + 1;
    }

    void calculatePositions(std::shared_ptr<BTreeNode> node, float x, float y, float hSpacing, int depth,
                           std::vector<std::pair<std::shared_ptr<BTreeNode>, NodePosition>>& positions) {
        if (!node) return;

        positions.push_back({node, {x, y, depth}});

        if (!node->isLeaf) {
            int numChildren = node->children.size();
            float totalWidth = (numChildren - 1) * hSpacing;
            float startX = x - totalWidth / 2;

            for (int i = 0; i < numChildren; i++) {
                float childX = startX + i * hSpacing;
                calculatePositions(node->children[i], childX, y + BASE_LEVEL_SPACING, 
                                 hSpacing * 0.7f, depth + 1, positions);
            }
        }
    }
    
    TreeBounds calculateTreeBounds(const std::vector<std::pair<std::shared_ptr<BTreeNode>, NodePosition>>& positions) {
        TreeBounds bounds = {INFINITY, -INFINITY, INFINITY, -INFINITY};
        
        for (const auto& [node, pos] : positions) {
            int numKeys = node->keys.size();
            float keySpacing = BASE_KEY_SPACING;
            float totalWidth = numKeys * keySpacing;
            
            float leftX = pos.x - totalWidth / 2;
            float rightX = pos.x + totalWidth / 2;
            
            bounds.minX = std::min(bounds.minX, leftX);
            bounds.maxX = std::max(bounds.maxX, rightX);
            bounds.minY = std::min(bounds.minY, pos.y);
            bounds.maxY = std::max(bounds.maxY, pos.y + NODE_HEIGHT);
        }
        
        return bounds;
    }

    void drawNode(std::shared_ptr<BTreeNode> node, float x, float y, float scale) {
        int numKeys = node->keys.size();
        float keySpacing = BASE_KEY_SPACING * scale;
        float nodeHeight = NODE_HEIGHT * scale;
        float totalWidth = numKeys * keySpacing;
        float startX = x - totalWidth / 2;

        // Apply view transformation
        float screenX = (startX + viewOffsetX) * zoomLevel;
        float screenY = (y + viewOffsetY) * zoomLevel;

        // Draw node shadow
        sf::RectangleShape shadowRect({totalWidth * zoomLevel, nodeHeight * zoomLevel});
        shadowRect.setPosition({screenX + 3, screenY + 3});
        shadowRect.setFillColor(sf::Color(0, 0, 0, 50));
        window.draw(shadowRect);

        // Draw node background with gradient effect
        sf::RectangleShape nodeRect({totalWidth * zoomLevel, nodeHeight * zoomLevel});
        nodeRect.setPosition({screenX, screenY});
        nodeRect.setFillColor(ORANGE);
        nodeRect.setOutlineColor(DAVY_GRAY);
        nodeRect.setOutlineThickness(3 * scale * zoomLevel);
        window.draw(nodeRect);

        // Draw keys
        for (int i = 0; i < numKeys; i++) {
            unsigned int fontSize = static_cast<unsigned int>(22 * scale * zoomLevel);
            if (fontSize < 8) fontSize = 8;
            if (fontSize > 32) fontSize = 32;
            
            sf::Text keyText(font, std::to_string(node->keys[i]), fontSize);
            keyText.setFillColor(sf::Color::White);
            keyText.setStyle(sf::Text::Bold);
            
            sf::FloatRect textBounds = keyText.getLocalBounds();
            float textX = screenX + i * keySpacing * zoomLevel + (keySpacing * zoomLevel) / 2 - textBounds.size.x / 2;
            float textY = screenY + (nodeHeight * zoomLevel) / 2 - textBounds.size.y / 2 - 5 * scale * zoomLevel;
            keyText.setPosition({textX, textY});
            window.draw(keyText);

            // Draw vertical separators
            if (i < numKeys - 1) {
                sf::RectangleShape separator({2.5f * scale * zoomLevel, nodeHeight * zoomLevel});
                separator.setPosition({screenX + (i + 1) * keySpacing * zoomLevel, screenY});
                separator.setFillColor(DAVY_GRAY);
                window.draw(separator);
            }
        }
    }

    void drawEdge(float x1, float y1, float x2, float y2, float scale) {
        float nodeHeight = NODE_HEIGHT * scale;
        
        // Apply view transformation
        float screenX1 = (x1 + viewOffsetX) * zoomLevel;
        float screenY1 = (y1 + nodeHeight + viewOffsetY) * zoomLevel;
        float screenX2 = (x2 + viewOffsetX) * zoomLevel;
        float screenY2 = (y2 + viewOffsetY) * zoomLevel;
        
        // Draw thicker edges
        sf::Vertex line[] = {
            {{screenX1, screenY1}, DAVY_GRAY},
            {{screenX2, screenY2}, DAVY_GRAY}
        };
        window.draw(line, 2, sf::PrimitiveType::Lines);
        
        // Draw edge highlight
        sf::Vertex highlight[] = {
            {{screenX1 + 1, screenY1 + 1}, sf::Color(DAVY_GRAY.r, DAVY_GRAY.g, DAVY_GRAY.b, 100)},
            {{screenX2 + 1, screenY2 + 1}, sf::Color(DAVY_GRAY.r, DAVY_GRAY.g, DAVY_GRAY.b, 100)}
        };
        window.draw(highlight, 2, sf::PrimitiveType::Lines);
    }

public:
    BTreeVisualizer() : tree(MIN_DEGREE), 
                       window(sf::VideoMode({1400, 900}), "B-Tree Visualizer | DSA Project"),
                       font(std::string(ASSETS_PATH) + "/ARIAL.TTF") {
        window.setFramerateLimit(60);
    }

    void run() {
        while (window.isOpen()) {
            handleEvents();
            render();
        }
    }

private:
    void handleEvents() {
        while (std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            
            if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
                if (textEntered->unicode >= '0' && textEntered->unicode <= '9') {
                    inputBuffer += static_cast<char>(textEntered->unicode);
                } else if (textEntered->unicode == '\b' && !inputBuffer.empty()) {
                    inputBuffer.pop_back();
                }
            }
            
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::Enter && !inputBuffer.empty()) {
                    int value = std::stoi(inputBuffer);
                    tree.insert(value);
                    insertedKeys.push_back(value);
                    inputBuffer.clear();
                }
                
                // Clear tree with Delete or Backspace (when input is empty)
                if (keyPressed->code == sf::Keyboard::Key::Delete || 
                    (keyPressed->code == sf::Keyboard::Key::Backspace && inputBuffer.empty())) {
                    tree = BTree(MIN_DEGREE);
                    insertedKeys.clear();
                    inputBuffer.clear();
                    viewOffsetX = 0.0f;
                    viewOffsetY = 0.0f;
                    zoomLevel = 1.0f;
                }
                
                // Reset view with R key
                if (keyPressed->code == sf::Keyboard::Key::R) {
                    viewOffsetX = 0.0f;
                    viewOffsetY = 0.0f;
                    zoomLevel = 1.0f;
                }
                
                // Zoom in with Plus/Equal key
                if (keyPressed->code == sf::Keyboard::Key::Equal || 
                    keyPressed->code == sf::Keyboard::Key::Add ||
                    keyPressed->code == sf::Keyboard::Key::RBracket) {  // ] key as alternative
                    zoomLevel *= 1.15f;
                    zoomLevel = std::min(zoomLevel, 3.0f);
                }
                
                // Zoom out with Minus key
                if (keyPressed->code == sf::Keyboard::Key::Hyphen || 
                    keyPressed->code == sf::Keyboard::Key::Subtract ||
                    keyPressed->code == sf::Keyboard::Key::LBracket) {  // [ key as alternative
                    zoomLevel *= 0.85f;
                    zoomLevel = std::max(zoomLevel, 0.1f);
                }
            }
            
            // Mouse wheel zoom
            if (const auto* mouseWheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                if (mouseWheel->wheel == sf::Mouse::Wheel::Vertical) {
                    // Reverse the zoom direction for natural touchpad scrolling
                    float zoomFactor = mouseWheel->delta > 0 ? 0.9f : 1.1f;
                    zoomLevel *= zoomFactor;
                    zoomLevel = std::max(0.1f, std::min(zoomLevel, 3.0f));
                }
            }
            
            // Mouse drag for panning
            if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mousePressed->button == sf::Mouse::Button::Left) {
                    isDragging = true;
                    lastMousePos = sf::Mouse::getPosition(window);
                }
            }
            
            if (const auto* mouseReleased = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (mouseReleased->button == sf::Mouse::Button::Left) {
                    isDragging = false;
                }
            }
            
            if (const auto* mouseMoved = event->getIf<sf::Event::MouseMoved>()) {
                if (isDragging) {
                    sf::Vector2i currentPos = {mouseMoved->position.x, mouseMoved->position.y};
                    sf::Vector2i delta = currentPos - lastMousePos;
                    viewOffsetX += delta.x / zoomLevel;
                    viewOffsetY += delta.y / zoomLevel;
                    lastMousePos = currentPos;
                }
            }
        }
    }

    void render() {
        window.clear(DARK_BG);
        
        // Update animation
        pulseTime = clock.getElapsedTime().asSeconds();

        // Draw tree
        if (tree.root) {
            // Calculate initial positions
            std::vector<std::pair<std::shared_ptr<BTreeNode>, NodePosition>> positions;
            calculatePositions(tree.root, 700, 120, 400, 0, positions);
            
            // Calculate tree bounds
            TreeBounds bounds = calculateTreeBounds(positions);
            float treeWidth = bounds.maxX - bounds.minX;
            
            // Auto-scale to fit if tree is too wide
            float scale = 1.0f;
            float availableWidth = 1400.0f;
            
            if (treeWidth > availableWidth * 0.9f) {
                scale = (availableWidth * 0.9f) / treeWidth;
                if (scale < 0.3f) scale = 0.3f;
            }
            
            // Recalculate with proper spacing
            positions.clear();
            calculatePositions(tree.root, 700, 120, 400 * scale, 0, positions);

            // Draw edges first
            for (const auto& [node, pos] : positions) {
                if (!node->isLeaf) {
                    for (int i = 0; i < node->children.size(); i++) {
                        for (const auto& [childNode, childPos] : positions) {
                            if (childNode == node->children[i]) {
                                drawEdge(pos.x, pos.y, childPos.x, childPos.y, scale);
                                break;
                            }
                        }
                    }
                }
            }

            // Draw nodes
            for (const auto& [node, pos] : positions) {
                drawNode(node, pos.x, pos.y, scale);
            }
        }

        // Draw header bar
        sf::RectangleShape headerBar({1400, 80});
        headerBar.setPosition({0, 0});
        headerBar.setFillColor(ACCENT_DARK);
        window.draw(headerBar);
        
        // Draw title
        sf::Text title(font, "B-TREE VISUALIZER", 32);
        title.setFillColor(ORANGE);
        title.setStyle(sf::Text::Bold);
        title.setPosition({30, 20});
        window.draw(title);
        
        // Draw subtitle
        sf::Text subtitle(font, "Interactive Data Structure Explorer", 16);
        subtitle.setFillColor(LIGHT_GRAY);
        subtitle.setPosition({32, 55});
        window.draw(subtitle);

        // Draw side panel
        sf::RectangleShape sidePanel({380, 720});
        sidePanel.setPosition({1400 - 380, 80});
        sidePanel.setFillColor(ACCENT_DARK);
        window.draw(sidePanel);
        
        // Input section with modern design
        sf::RectangleShape inputSection({340, 110});
        inputSection.setPosition({1040, 90});
        inputSection.setFillColor(DAVY_GRAY);
        inputSection.setOutlineColor(ORANGE);
        inputSection.setOutlineThickness(2);
        window.draw(inputSection);
        
        sf::Text inputLabel(font, "INSERT VALUE", 14);
        inputLabel.setFillColor(ORANGE);
        inputLabel.setStyle(sf::Text::Bold);
        inputLabel.setPosition({1055, 98});
        window.draw(inputLabel);
        
        // Input box with pulse effect
        float pulse = std::sin(pulseTime * 3.0f) * 0.5f + 0.5f;
        sf::RectangleShape inputBox({310, 45});
        inputBox.setPosition({1055, 125});
        inputBox.setFillColor(DARK_BG);
        inputBox.setOutlineColor(sf::Color(ORANGE.r, ORANGE.g, ORANGE.b, static_cast<unsigned char>(100 + pulse * 155)));
        inputBox.setOutlineThickness(2);
        window.draw(inputBox);

        sf::Text inputText(font, inputBuffer.empty() ? "Type a number..." : inputBuffer, 22);
        inputText.setFillColor(inputBuffer.empty() ? sf::Color(LIGHT_GRAY.r, LIGHT_GRAY.g, LIGHT_GRAY.b, 100) : LIGHT_GRAY);
        inputText.setPosition({1070, 137});
        window.draw(inputText);
        
        // Cursor blink
        if (inputBuffer.empty() == false && static_cast<int>(pulseTime * 2) % 2 == 0) {
            sf::RectangleShape cursor({2, 28});
            cursor.setPosition({1070 + inputText.getLocalBounds().size.x + 5, 138});
            cursor.setFillColor(ORANGE);
            window.draw(cursor);
        }

        // Controls section
        sf::Text controlsTitle(font, "CONTROLS", 16);
        controlsTitle.setFillColor(ORANGE);
        controlsTitle.setStyle(sf::Text::Bold);
        controlsTitle.setPosition({1055, 215});
        window.draw(controlsTitle);
        
        std::vector<std::string> controls = {
            "ENTER - Insert value",
            "DELETE - Clear tree",
            "R - Reset view",
            "= or ] - Zoom in",
            "- or [ - Zoom out",
            "Mouse Drag - Pan"
        };
        
        float controlY = 245;
        for (const auto& control : controls) {
            sf::Text controlText(font, "• " + control, 13);
            controlText.setFillColor(LIGHT_GRAY);
            controlText.setPosition({1055, controlY});
            window.draw(controlText);
            controlY += 25;
        }

        // Tree info section
        sf::Text infoTitle(font, "TREE INFO", 16);
        infoTitle.setFillColor(ORANGE);
        infoTitle.setStyle(sf::Text::Bold);
        infoTitle.setPosition({1055, 405});
        window.draw(infoTitle);
        
        std::stringstream infoSS;
        infoSS << "Degree: " << MIN_DEGREE << "\n";
        infoSS << "Nodes: " << insertedKeys.size() << "\n";
        infoSS << "Zoom: " << static_cast<int>(zoomLevel * 100) << "%";
        
        sf::Text infoText(font, infoSS.str(), 13);
        infoText.setFillColor(LIGHT_GRAY);
        infoText.setPosition({1055, 435});
        infoText.setLineSpacing(1.4f);
        window.draw(infoText);

        // Inserted keys section
        sf::Text keysTitle(font, "INSERTED VALUES", 16);
        keysTitle.setFillColor(ORANGE);
        keysTitle.setStyle(sf::Text::Bold);
        keysTitle.setPosition({1055, 525});
        window.draw(keysTitle);
        
        sf::RectangleShape keysBox({340, 150});
        keysBox.setPosition({1040, 555});
        keysBox.setFillColor(DAVY_GRAY);
        window.draw(keysBox);
        
        std::stringstream keysSS;
        for (size_t i = 0; i < insertedKeys.size() && i < 30; i++) {
            keysSS << insertedKeys[i];
            if (i < insertedKeys.size() - 1) keysSS << ", ";
            if ((i + 1) % 8 == 0) keysSS << "\n";
        }
        if (insertedKeys.size() > 30) keysSS << "\n...";
        
        sf::Text keysText(font, keysSS.str(), 12);
        keysText.setFillColor(LIGHT_GRAY);
        keysText.setPosition({1055, 565});
        keysText.setLineSpacing(1.3f);
        window.draw(keysText);

        // Footer with credits
        sf::RectangleShape footerBar({380, 75});
        footerBar.setPosition({1400 - 380, 720});
        footerBar.setFillColor(sf::Color(ACCENT_DARK.r - 10, ACCENT_DARK.g - 10, ACCENT_DARK.b - 10));
        window.draw(footerBar);
        
        sf::Text credits(font, "Developed by", 12);
        credits.setFillColor(sf::Color(LIGHT_GRAY.r, LIGHT_GRAY.g, LIGHT_GRAY.b, 180));
        credits.setPosition({1055, 733});
        window.draw(credits);
        
        sf::Text author(font, "Prabesh Bastola", 20);
        author.setFillColor(ORANGE);
        author.setStyle(sf::Text::Bold);
        author.setPosition({1055, 753});
        window.draw(author);
        
        sf::Text rollNo(font, "080BCT053", 15);
        rollNo.setFillColor(LIGHT_GRAY);
        rollNo.setPosition({1260, 756});
        window.draw(rollNo);

        window.display();
    }
};

int main() {
    BTreeVisualizer visualizer;
    visualizer.run();
    return 0;
}