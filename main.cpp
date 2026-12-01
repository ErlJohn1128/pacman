#include <SFML/Graphics.hpp>
#include <array>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <queue>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <unordered_map>
/*
    Pacman Classic Map

    To be able to understand this, be familiar with the classic pacman map.
    Acronyms was used to represent the sprite in the map. The following are the expanded form:

    NON = None
    
    # Outerwall - Intersection that can been in outermost corners
    OUL = Outerwall Upper Left Corner
    OUR = Outerwall Upper Left Corner
    OLL = Outerwall Lower Left Corner
    OLR = Outerwall Lower Right Corner

    # Outerwall - Intersections that can be seen in the Ghost House and near the warp tunnel
    OTR = Outerwall Top Right Corner
    OTL = Outerwall Top Left Corner
    OBR = Outerwall Bottom Right Corner
    OBL = Outerwall Bottom Left Corner

    # Outerwalls, Walls
    OTW = Outerwall Top Wall
    OBW = Outerwall Bottom Wall
    OLW = Outerwall Left Wall
    ORW = Outerwall Right Wall

    # Innerwall - Intersection
    IUL = Innerwalll Upper Left Corner
    IUR = Innerwall Upper Right Corner
    ILL = Innerwall Lower Left
    ILR = Innerwall Lower Right

    # Innerwall - Walls
    IVW = Innerwall Vertical Wall
    IHW = Innerwall Horizontal Wall

    # Collectibles
    PDS = Pacdot Space
    PPS = Power Pellet Space
*/

enum class TileType : uint8_t {
    NON,
    // Outerwalls - Intersections
    OUL, OUR, OLL, OLR, OTR, OTL, OBR, OBL,

    // Outerwalls- Walls
    OTW, OBW, OLW, ORW,

    // Innerwalls - Intersections
    IUL, IUR, ILL, ILR,

    // Innerwalls - Walls
    IVW, IHW,

    // Collectibles
    PDS, PPS
};

struct TileInfo {
    int rectX;
    int rectY;
    bool visible;
};

// Sprite Properties [ If want to know the mapping, please see the texture file named map.png ]
static const TileInfo TILE_LOOKUP[] = {
    // TileType::NON
    {   0,  0, false },

    // Outerwall - Intersections
    { 234,  0, true  }, // OUL
    { 225,  0, true  }, // OUR
    { 270,  0, true  }, // OLL
    { 261,  0, true  }, // OLR

    // Outerwall - Intersections
    { 279,  9, true  }, // OTR
    { 288,  9, true  }, // OTL
    { 315,  9, true  }, // OBR
    { 324,  9, true  }, // OBL

    // Outerwall - Walls
    { 315,  0, true  }, // OTW
    { 333,  0, true  }, // OBW
    { 252,  0, true  }, // OLW
    { 243,  0, true  }, // ORW

    // Innerwall - Intersections
    { 288, 36, true }, // IUL
    { 279, 36, true }, // IUR
    { 324, 36, true }, // ILL
    { 315, 36, true }, // ILR

    // Innerwall - Walls
    { 306, 36, true }, // IVW
    { 270, 36, true }, // IHW

    // Collectibles
    { 351, 45, true }, // PDS
    { 360, 45, true }  // PPS
};

bool isWall(TileType tile) {
    switch (tile)
    {
        case TileType::NON:
            return false;
        case TileType::PPS:
            return false;
        case TileType::PDS:
            return false;
        default:
            return true;
    }
}

enum class Direction : std::size_t {
    Right,
    Left,
    Up,
    Down
};

enum class GameState {
    Title,
    Playing,
    Paused,
    GameOver,
    Won
};

struct GridPosition {
    int row;
    int col;
};

struct Ghost {
    GridPosition position;
    GridPosition spawn;
    sf::Color color;
    float moveTimer = 0.f;
};

GridPosition directionOffset(Direction direction) {
    switch (direction) {
        case Direction::Right: return { 0, 1 };
        case Direction::Left: return { 0, -1 };
        case Direction::Up: return { -1, 0 };
        case Direction::Down: return { 1, 0 };
    }

    return { 0, 0 };
}

float pixelTextWidth(std::string_view text, float scale) {
    return text.empty() ? 0.f : static_cast<float>(text.size()) * 6.f * scale - scale;
}

void drawPixelText(sf::RenderTarget& target, std::string_view text, sf::Vector2f position,
                   float scale, sf::Color color) {
    using Glyph = std::array<std::string_view, 7>;
    static const std::unordered_map<char, Glyph> glyphs = {
        { 'A', { "01110", "10001", "10001", "11111", "10001", "10001", "10001" } },
        { 'B', { "11110", "10001", "10001", "11110", "10001", "10001", "11110" } },
        { 'C', { "01111", "10000", "10000", "10000", "10000", "10000", "01111" } },
        { 'D', { "11110", "10001", "10001", "10001", "10001", "10001", "11110" } },
        { 'E', { "11111", "10000", "10000", "11110", "10000", "10000", "11111" } },
        { 'F', { "11111", "10000", "10000", "11110", "10000", "10000", "10000" } },
        { 'G', { "01111", "10000", "10000", "10111", "10001", "10001", "01111" } },
        { 'H', { "10001", "10001", "10001", "11111", "10001", "10001", "10001" } },
        { 'I', { "11111", "00100", "00100", "00100", "00100", "00100", "11111" } },
        { 'J', { "00111", "00010", "00010", "00010", "10010", "10010", "01100" } },
        { 'K', { "10001", "10010", "10100", "11000", "10100", "10010", "10001" } },
        { 'L', { "10000", "10000", "10000", "10000", "10000", "10000", "11111" } },
        { 'M', { "10001", "11011", "10101", "10101", "10001", "10001", "10001" } },
        { 'N', { "10001", "11001", "10101", "10011", "10001", "10001", "10001" } },
        { 'O', { "01110", "10001", "10001", "10001", "10001", "10001", "01110" } },
        { 'P', { "11110", "10001", "10001", "11110", "10000", "10000", "10000" } },
        { 'Q', { "01110", "10001", "10001", "10001", "10101", "10010", "01101" } },
        { 'R', { "11110", "10001", "10001", "11110", "10100", "10010", "10001" } },
        { 'S', { "01111", "10000", "10000", "01110", "00001", "00001", "11110" } },
        { 'T', { "11111", "00100", "00100", "00100", "00100", "00100", "00100" } },
        { 'U', { "10001", "10001", "10001", "10001", "10001", "10001", "01110" } },
        { 'V', { "10001", "10001", "10001", "10001", "10001", "01010", "00100" } },
        { 'W', { "10001", "10001", "10001", "10101", "10101", "10101", "01010" } },
        { 'X', { "10001", "10001", "01010", "00100", "01010", "10001", "10001" } },
        { 'Y', { "10001", "10001", "01010", "00100", "00100", "00100", "00100" } },
        { 'Z', { "11111", "00001", "00010", "00100", "01000", "10000", "11111" } },
        { '0', { "01110", "10001", "10011", "10101", "11001", "10001", "01110" } },
        { '1', { "00100", "01100", "00100", "00100", "00100", "00100", "01110" } },
        { '2', { "01110", "10001", "00001", "00010", "00100", "01000", "11111" } },
        { '3', { "11110", "00001", "00001", "01110", "00001", "00001", "11110" } },
        { '4', { "00010", "00110", "01010", "10010", "11111", "00010", "00010" } },
        { '5', { "11111", "10000", "10000", "11110", "00001", "00001", "11110" } },
        { '6', { "01110", "10000", "10000", "11110", "10001", "10001", "01110" } },
        { '7', { "11111", "00001", "00010", "00100", "01000", "01000", "01000" } },
        { '8', { "01110", "10001", "10001", "01110", "10001", "10001", "01110" } },
        { '9', { "01110", "10001", "10001", "01111", "00001", "00001", "01110" } },
        { '!', { "00100", "00100", "00100", "00100", "00100", "00000", "00100" } }
    };

    sf::RectangleShape pixel({ scale, scale });
    pixel.setFillColor(color);
    float cursorX = position.x;

    for (const char character : text) {
        const char normalized = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
        const auto glyph = glyphs.find(normalized);
        if (glyph != glyphs.end()) {
            for (std::size_t row = 0; row < glyph->second.size(); ++row) {
                for (std::size_t col = 0; col < glyph->second[row].size(); ++col) {
                    if (glyph->second[row][col] == '1') {
                        pixel.setPosition({ cursorX + static_cast<float>(col) * scale,
                                            position.y + static_cast<float>(row) * scale });
                        target.draw(pixel);
                    }
                }
            }
        }

        cursorX += 6.f * scale;
    }
}

int main() {
    constexpr int boxWidth = 750;
    constexpr int boxHeight = 900;

    sf::RenderWindow window(sf::VideoMode({ boxWidth, boxHeight }), "Pacman", sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);

    // Just an lias for concise grid layout
    using T = TileType;

    const T originalTileMap[36][30] = {
        // Rows 0-2: Scoreboard space
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},

        // Upper Maze Section
        {T::NON,T::OUL,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OUR,T::NON},
        {T::NON,T::OLW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::IUL,T::IHW,T::IHW,T::IUR,T::PDS,T::IUL,T::IHW,T::IHW,T::IHW,T::IUR,T::PDS,T::IVW,T::IVW,T::PDS,T::IUL,T::IHW,T::IHW,T::IHW,T::IUR,T::PDS,T::IUL,T::IHW,T::IHW,T::IUR,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PPS,T::IVW,T::NON,T::NON,T::IVW,T::PDS,T::IVW,T::NON,T::NON,T::NON,T::IVW,T::PDS,T::IVW,T::IVW,T::PDS,T::IVW,T::NON,T::NON,T::NON,T::IVW,T::PDS,T::IVW,T::NON,T::NON,T::IVW,T::PPS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::ILL,T::IHW,T::IHW,T::ILR,T::PDS,T::ILL,T::IHW,T::IHW,T::IHW,T::ILR,T::PDS,T::ILL,T::ILR,T::PDS,T::ILL,T::IHW,T::IHW,T::IHW,T::ILR,T::PDS,T::ILL,T::IHW,T::IHW,T::ILR,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::IUL,T::IHW,T::IHW,T::IUR,T::PDS,T::IUL,T::IUR,T::PDS,T::IUL,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IUR,T::PDS,T::IUL,T::IUR,T::PDS,T::IUL,T::IHW,T::IHW,T::IUR,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::ILL,T::IHW,T::IHW,T::ILR,T::PDS,T::IVW,T::IVW,T::PDS,T::ILL,T::IHW,T::IHW,T::IUR,T::IUL,T::IHW,T::IHW,T::ILR,T::PDS,T::IVW,T::IVW,T::PDS,T::ILL,T::IHW,T::IHW,T::ILR,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLL,T::OBW,T::OBW,T::OBW,T::OBW,T::OTR,T::PDS,T::IVW,T::ILL,T::IHW,T::IHW,T::IUR,T::NON,T::IVW,T::IVW,T::NON,T::IUL,T::IHW,T::IHW,T::ILR,T::IVW,T::PDS,T::OTL,T::OBW,T::OBW,T::OBW,T::OBW,T::OLR,T::NON},

        // Middle Maze Section
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::OLW,T::PDS,T::IVW,T::IUL,T::IHW,T::IHW,T::ILR,T::NON,T::ILL,T::ILR,T::NON,T::ILL,T::IHW,T::IHW,T::IUR,T::IVW,T::PDS,T::ORW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::OLW,T::PDS,T::IVW,T::IVW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::IVW,T::IVW,T::PDS,T::ORW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::OLW,T::PDS,T::IVW,T::IVW,T::NON,T::OTL,T::OBW,T::OBW,T::IHW,T::IHW,T::OBW,T::OBW,T::OTR,T::NON,T::IVW,T::IVW,T::PDS,T::ORW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},
        {T::NON,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OBR,T::PDS,T::ILL,T::ILR,T::NON,T::ORW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::OLW,T::NON,T::ILL,T::ILR,T::PDS,T::OBL,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::NON},
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::PDS,T::NON,T::NON,T::NON,T::ORW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::OLW,T::NON,T::NON,T::NON,T::PDS,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},
        {T::NON,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OTR,T::PDS,T::IUL,T::IUR,T::NON,T::ORW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::OLW,T::NON,T::IUL,T::IUR,T::PDS,T::OTL,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::NON},
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::OLW,T::PDS,T::IVW,T::IVW,T::NON,T::OBL,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OTW,T::OBR,T::NON,T::IVW,T::IVW,T::PDS,T::ORW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::OLW,T::PDS,T::IVW,T::IVW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::IVW,T::IVW,T::PDS,T::ORW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::OLW,T::PDS,T::IVW,T::IVW,T::NON,T::IUL,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IUR,T::NON,T::IVW,T::IVW,T::PDS,T::ORW,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},

        // Lower Maze Section
        {T::NON,T::OUL,T::OTW,T::OTW,T::OTW,T::OTW,T::OBR,T::PDS,T::ILL,T::ILR,T::NON,T::ILL,T::IHW,T::IHW,T::IUR,T::IUL,T::IHW,T::IHW,T::ILR,T::NON,T::ILL,T::ILR,T::PDS,T::OBL,T::OTW,T::OTW,T::OTW,T::OTW,T::OUR,T::NON},
        {T::NON,T::OLW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::IUL,T::IHW,T::IHW,T::IUR,T::PDS,T::IUL,T::IHW,T::IHW,T::IHW,T::IUR,T::PDS,T::IVW,T::IVW,T::PDS,T::IUL,T::IHW,T::IHW,T::IHW,T::IUR,T::PDS,T::IUL,T::IHW,T::IHW,T::IUR,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::ILL,T::IHW,T::IUR,T::IVW,T::PDS,T::ILL,T::IHW,T::IHW,T::IHW,T::ILR,T::PDS,T::ILL,T::ILR,T::PDS,T::ILL,T::IHW,T::IHW,T::IHW,T::ILR,T::PDS,T::IVW,T::IUL,T::IHW,T::ILR,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PPS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::NON,T::NON,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PPS,T::ORW,T::NON},
        {T::NON,T::ILL,T::IHW,T::IUR,T::PDS,T::IVW,T::IVW,T::PDS,T::IUL,T::IUR,T::PDS,T::IUL,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IUR,T::PDS,T::IUL,T::IUR,T::PDS,T::IVW,T::IVW,T::PDS,T::IUL,T::IHW,T::ILR,T::NON},
        {T::NON,T::IUL,T::IHW,T::ILR,T::PDS,T::ILL,T::ILR,T::PDS,T::IVW,T::IVW,T::PDS,T::ILL,T::IHW,T::IHW,T::IUR,T::IUL,T::IHW,T::IHW,T::ILR,T::PDS,T::IVW,T::IVW,T::PDS,T::ILL,T::ILR,T::PDS,T::ILL,T::IHW,T::IUR,T::NON},
        {T::NON,T::OLW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PDS,T::PDS,T::IVW,T::IVW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::IUL,T::IHW,T::IHW,T::IHW,T::IHW,T::ILR,T::ILL,T::IHW,T::IHW,T::IUR,T::PDS,T::IVW,T::IVW,T::PDS,T::IUL,T::IHW,T::IHW,T::ILR,T::ILL,T::IHW,T::IHW,T::IHW,T::IHW,T::IUR,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::ILL,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::ILR,T::PDS,T::ILL,T::ILR,T::PDS,T::ILL,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::IHW,T::ILR,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLW,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::PDS,T::ORW,T::NON},
        {T::NON,T::OLL,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OBW,T::OLR,T::NON},

        // Rows 34-35: Bottom UI space
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON},
        {T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON,T::NON}
    };

    constexpr int mapRows = 36;
    constexpr int mapCols = 30;
    constexpr int tileWidth = 8;
    constexpr int tileHeight = 8;
    constexpr float tileSize = 25.f;
    constexpr float tileScale = tileSize / tileWidth;
    constexpr float playerStepSeconds = 0.15f;
    constexpr float powerDurationSeconds = 8.f;

    window.setKeyRepeatEnabled(false);

    sf::Texture mapTexture;
    if (!mapTexture.loadFromFile("map.png")) {
        std::cerr << "Could not load map.png\n";
        return 1;
    }

    constexpr std::array<std::string_view, 4> animationFolders = {
        "pacman-right", "pacman-left", "pacman-up", "pacman-down"
    };
    std::array<std::array<sf::Texture, 3>, 4> pacmanTextures;
    for (std::size_t direction = 0; direction < animationFolders.size(); ++direction) {
        for (std::size_t frame = 0; frame < pacmanTextures[direction].size(); ++frame) {
            const std::string path = std::string(animationFolders[direction]) + "/" +
                                     std::to_string(frame + 1) + ".png";
            if (!pacmanTextures[direction][frame].loadFromFile(path)) {
                std::cerr << "Could not load " << path << '\n';
                return 1;
            }
        }
    }

    sf::Sprite tileSprite(mapTexture);
    tileSprite.setScale({ tileScale, tileScale });

    T tileMap[mapRows][mapCols]{};
    GridPosition playerPosition{ 32, 15 };
    Direction playerDirection = Direction::Left;
    Direction requestedDirection = Direction::Left;
    std::array<Ghost, 4> ghosts{};
    const std::array<GridPosition, 4> ghostSpawns = {
        GridPosition{ 16, 14 }, GridPosition{ 16, 15 },
        GridPosition{ 17, 14 }, GridPosition{ 17, 15 }
    };
    const std::array<sf::Color, 4> ghostColors = {
        sf::Color(255, 65, 75), sf::Color(255, 165, 205),
        sf::Color(70, 220, 255), sf::Color(255, 165, 55)
    };
    for (std::size_t index = 0; index < ghosts.size(); ++index) {
        ghosts[index].spawn = ghostSpawns[index];
        ghosts[index].color = ghostColors[index];
    }

    GameState gameState = GameState::Title;
    int score = 0;
    int lives = 3;
    int remainingPellets = 0;
    float powerTimer = 0.f;
    float invulnerableTimer = 0.f;
    float playerMoveTimer = 0.f;
    float animationTimer = 0.f;
    float gameElapsed = 0.f;

    auto resetWorld = [&]() {
        remainingPellets = 0;
        for (int row = 0; row < mapRows; ++row) {
            for (int col = 0; col < mapCols; ++col) {
                tileMap[row][col] = originalTileMap[row][col];
                if (tileMap[row][col] == T::PDS || tileMap[row][col] == T::PPS) {
                    ++remainingPellets;
                }
            }
        }

        playerPosition = { 32, 15 };
        playerDirection = Direction::Left;
        requestedDirection = Direction::Left;
        score = 0;
        lives = 3;
        powerTimer = 0.f;
        invulnerableTimer = 0.f;
        playerMoveTimer = 0.f;
        animationTimer = 0.f;
        gameElapsed = 0.f;

        for (Ghost& ghost : ghosts) {
            ghost.position = ghost.spawn;
            ghost.moveTimer = 0.f;
        }
    };
    resetWorld();

    auto isInsideMaze = [](int row, int col) {
        return row >= 3 && row < 33 && col >= 1 && col < 29;
    };
    auto canEnter = [&](int row, int col) {
        return isInsideMaze(row, col) && !isWall(tileMap[row][col]);
    };
    auto collectPellet = [&]() {
        T& tile = tileMap[playerPosition.row][playerPosition.col];
        if (tile == T::PDS) {
            score += 10;
            --remainingPellets;
            tile = T::NON;
        } else if (tile == T::PPS) {
            score += 50;
            --remainingPellets;
            tile = T::NON;
            powerTimer = powerDurationSeconds;
        }

        if (remainingPellets == 0) {
            gameState = GameState::Won;
        }
    };

    std::mt19937 randomEngine(std::random_device{}());
    const std::array<Direction, 4> directions = {
        Direction::Up, Direction::Right, Direction::Down, Direction::Left
    };
    auto moveGhostTowardPlayer = [&](Ghost& ghost, std::size_t ghostIndex) {
        GridPosition target = playerPosition;
        if (ghostIndex == 1) {
            const GridPosition offset = directionOffset(playerDirection);
            for (int step = 0; step < 3; ++step) {
                const GridPosition ahead{ target.row + offset.row, target.col + offset.col };
                if (!canEnter(ahead.row, ahead.col)) {
                    break;
                }
                target = ahead;
            }
        } else if (ghostIndex == 3 && gameElapsed < 5.f) {
            constexpr std::array<GridPosition, 4> scatterTargets = {
                GridPosition{ 4, 2 }, GridPosition{ 4, 27 },
                GridPosition{ 32, 2 }, GridPosition{ 32, 27 }
            };
            target = scatterTargets[ghostIndex];
        }

        if (!canEnter(target.row, target.col)) {
            target = playerPosition;
        }

        std::array<std::array<int, mapCols>, mapRows> distance;
        for (auto& row : distance) {
            row.fill(-1);
        }

        std::queue<GridPosition> frontier;
        distance[target.row][target.col] = 0;
        frontier.push(target);
        while (!frontier.empty()) {
            const GridPosition current = frontier.front();
            frontier.pop();

            for (const Direction direction : directions) {
                const GridPosition offset = directionOffset(direction);
                const GridPosition next{ current.row + offset.row, current.col + offset.col };
                if (canEnter(next.row, next.col) && distance[next.row][next.col] == -1) {
                    distance[next.row][next.col] = distance[current.row][current.col] + 1;
                    frontier.push(next);
                }
            }
        }

        const int currentDistance = distance[ghost.position.row][ghost.position.col];
        if (currentDistance <= 0) {
            return;
        }

        std::array<Direction, 4> bestDirections{};
        std::size_t bestCount = 0;
        int bestDistance = currentDistance;
        for (const Direction direction : directions) {
            const GridPosition offset = directionOffset(direction);
            const GridPosition next{ ghost.position.row + offset.row, ghost.position.col + offset.col };
            if (!canEnter(next.row, next.col) || distance[next.row][next.col] < 0) {
                continue;
            }

            const int nextDistance = distance[next.row][next.col];
            if (nextDistance < bestDistance) {
                bestDistance = nextDistance;
                bestCount = 0;
            }
            if (nextDistance == bestDistance && nextDistance < currentDistance) {
                bestDirections[bestCount++] = direction;
            }
        }

        if (bestCount > 0) {
            std::uniform_int_distribution<std::size_t> chooseDirection(0, bestCount - 1);
            const GridPosition offset = directionOffset(bestDirections[chooseDirection(randomEngine)]);
            ghost.position.row += offset.row;
            ghost.position.col += offset.col;
        }
    };

    auto handleCollisions = [&]() {
        for (Ghost& ghost : ghosts) {
            if (ghost.position.row != playerPosition.row || ghost.position.col != playerPosition.col) {
                continue;
            }

            if (powerTimer > 0.f) {
                score += 200;
                ghost.position = ghost.spawn;
                ghost.moveTimer = 0.f;
            } else if (invulnerableTimer <= 0.f) {
                --lives;
                if (lives <= 0) {
                    gameState = GameState::GameOver;
                } else {
                    playerPosition = { 32, 15 };
                    playerDirection = Direction::Left;
                    requestedDirection = Direction::Left;
                    invulnerableTimer = 2.f;
                    playerMoveTimer = 0.f;
                    for (Ghost& resetGhost : ghosts) {
                        resetGhost.position = resetGhost.spawn;
                        resetGhost.moveTimer = 0.f;
                    }
                }
                return true;
            }
        }

        return false;
    };

    auto drawGhost = [&](const Ghost& ghost, bool frightened) {
        constexpr float radius = 9.f;
        const float centerX = static_cast<float>(ghost.position.col) * tileSize + tileSize / 2.f;
        const float centerY = static_cast<float>(ghost.position.row) * tileSize + tileSize / 2.f;

        sf::Color bodyColor = frightened ? sf::Color(35, 75, 235) : ghost.color;
        if (frightened && powerTimer < 2.f && static_cast<int>(gameElapsed * 8.f) % 2 == 0) {
            bodyColor = sf::Color::White;
        }

        sf::CircleShape body(radius);
        body.setPosition({ centerX - radius, centerY - radius });
        body.setFillColor(bodyColor);
        window.draw(body);

        sf::RectangleShape base({ radius * 2.f, radius });
        base.setPosition({ centerX - radius, centerY });
        base.setFillColor(bodyColor);
        window.draw(base);

        sf::CircleShape leftEye(3.f);
        leftEye.setPosition({ centerX - 5.f, centerY - 4.f });
        leftEye.setFillColor(sf::Color::White);
        window.draw(leftEye);

        sf::CircleShape rightEye(3.f);
        rightEye.setPosition({ centerX + 1.f, centerY - 4.f });
        rightEye.setFillColor(sf::Color::White);
        window.draw(rightEye);

        sf::CircleShape leftPupil(1.5f);
        leftPupil.setPosition({ centerX - 4.f, centerY - 3.f });
        leftPupil.setFillColor(sf::Color(20, 35, 120));
        window.draw(leftPupil);

        sf::CircleShape rightPupil(1.5f);
        rightPupil.setPosition({ centerX + 2.f, centerY - 3.f });
        rightPupil.setFillColor(sf::Color(20, 35, 120));
        window.draw(rightPupil);
    };

    auto drawCenteredText = [&](std::string_view text, float y, float scale, sf::Color color) {
        const float x = (static_cast<float>(boxWidth) - pixelTextWidth(text, scale)) / 2.f;
        drawPixelText(window, text, { x, y }, scale, color);
    };

    sf::Clock frameClock;
    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                continue;
            }

            const auto* keyEvent = event->getIf<sf::Event::KeyPressed>();
            if (keyEvent == nullptr) {
                continue;
            }

            const sf::Keyboard::Scancode key = keyEvent->scancode;
            if (gameState == GameState::Playing && key == sf::Keyboard::Scancode::Escape) {
                gameState = GameState::Paused;
            } else if (gameState == GameState::Paused &&
                       (key == sf::Keyboard::Scancode::Escape || key == sf::Keyboard::Scancode::Space)) {
                gameState = GameState::Playing;
            } else if ((gameState == GameState::Title || gameState == GameState::GameOver ||
                        gameState == GameState::Won) &&
                       (key == sf::Keyboard::Scancode::Enter || key == sf::Keyboard::Scancode::NumpadEnter ||
                        key == sf::Keyboard::Scancode::Space || key == sf::Keyboard::Scancode::R)) {
                resetWorld();
                gameState = GameState::Playing;
            }
        }

        const float deltaTime = std::min(frameClock.restart().asSeconds(), 0.1f);
        if (gameState == GameState::Playing) {
            gameElapsed += deltaTime;
            powerTimer = std::max(0.f, powerTimer - deltaTime);
            invulnerableTimer = std::max(0.f, invulnerableTimer - deltaTime);
            animationTimer += deltaTime;

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::W) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::Up)) {
                requestedDirection = Direction::Up;
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::D) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::Right)) {
                requestedDirection = Direction::Right;
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::S) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::Down)) {
                requestedDirection = Direction::Down;
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::A) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::Left)) {
                requestedDirection = Direction::Left;
            }

            playerMoveTimer += deltaTime;
            while (playerMoveTimer >= playerStepSeconds && gameState == GameState::Playing) {
                playerMoveTimer -= playerStepSeconds;
                GridPosition offset = directionOffset(requestedDirection);
                if (canEnter(playerPosition.row + offset.row, playerPosition.col + offset.col)) {
                    playerDirection = requestedDirection;
                }

                offset = directionOffset(playerDirection);
                const GridPosition next{ playerPosition.row + offset.row, playerPosition.col + offset.col };
                if (canEnter(next.row, next.col)) {
                    playerPosition = next;
                    collectPellet();
                    if (gameState == GameState::Playing) {
                        handleCollisions();
                    }
                }
            }

            constexpr std::array<float, 4> ghostMoveIntervals = { 0.30f, 0.34f, 0.38f, 0.42f };
            for (std::size_t index = 0; index < ghosts.size() && gameState == GameState::Playing; ++index) {
                Ghost& ghost = ghosts[index];
                ghost.moveTimer += deltaTime;
                while (ghost.moveTimer >= ghostMoveIntervals[index] && gameState == GameState::Playing) {
                    ghost.moveTimer -= ghostMoveIntervals[index];
                    moveGhostTowardPlayer(ghost, index);
                    if (handleCollisions()) {
                        break;
                    }
                }
            }
        }

        window.clear(sf::Color::Black);
        for (int row = 3; row < 34; ++row) {
            for (int col = 1; col < 29; ++col) {
                const T tile = tileMap[row][col];
                const TileInfo& info = TILE_LOOKUP[static_cast<std::size_t>(tile)];
                if (!info.visible) {
                    continue;
                }

                tileSprite.setTextureRect(sf::IntRect({ info.rectX, info.rectY }, { tileWidth, tileHeight }));
                tileSprite.setPosition({ static_cast<float>(col) * tileSize,
                                         static_cast<float>(row) * tileSize });
                window.draw(tileSprite);
            }
        }

        for (const Ghost& ghost : ghosts) {
            drawGhost(ghost, powerTimer > 0.f);
        }

        const std::size_t animationFrame = static_cast<std::size_t>(animationTimer / 0.1f) % 3;
        sf::Sprite pacmanSprite(pacmanTextures[static_cast<std::size_t>(playerDirection)][animationFrame]);
        pacmanSprite.setOrigin({ 8.f, 8.f });
        pacmanSprite.setScale({ 1.75f, 1.75f });
        pacmanSprite.setPosition({ static_cast<float>(playerPosition.col) * tileSize + tileSize / 2.f,
                                   static_cast<float>(playerPosition.row) * tileSize + tileSize / 2.f });
        if (invulnerableTimer > 0.f && static_cast<int>(invulnerableTimer * 8.f) % 2 == 0) {
            pacmanSprite.setColor(sf::Color(255, 255, 255, 100));
        }
        window.draw(pacmanSprite);

        drawPixelText(window, "SCORE", { 18.f, 15.f }, 2.f, sf::Color::White);
        drawPixelText(window, std::to_string(score), { 94.f, 15.f }, 2.f, sf::Color(255, 220, 50));
        drawPixelText(window, "LIVES", { 565.f, 15.f }, 2.f, sf::Color::White);
        drawPixelText(window, std::to_string(lives), { 647.f, 15.f }, 2.f, sf::Color(255, 220, 50));
        if (powerTimer > 0.f) {
            drawPixelText(window, "POWER", { 315.f, 15.f }, 2.f, sf::Color(100, 180, 255));
            sf::RectangleShape powerBarBackground({ 150.f, 10.f });
            powerBarBackground.setPosition({ 390.f, 18.f });
            powerBarBackground.setFillColor(sf::Color(25, 35, 80));
            window.draw(powerBarBackground);

            sf::RectangleShape powerBar({ 150.f * (powerTimer / powerDurationSeconds), 10.f });
            powerBar.setPosition({ 390.f, 18.f });
            powerBar.setFillColor(sf::Color(70, 160, 255));
            window.draw(powerBar);
        }

        if (gameState != GameState::Playing) {
            sf::RectangleShape overlay({ 600.f, 210.f });
            overlay.setPosition({ 75.f, 345.f });
            overlay.setFillColor(sf::Color(0, 0, 0, 225));
            overlay.setOutlineColor(sf::Color(40, 100, 255));
            overlay.setOutlineThickness(3.f);
            window.draw(overlay);

            if (gameState == GameState::Title) {
                drawCenteredText("PACMAN", 375.f, 8.f, sf::Color(255, 220, 40));
                drawCenteredText("PRESS ENTER TO START", 470.f, 2.f, sf::Color::White);
                drawCenteredText("WASD OR ARROWS TO MOVE", 510.f, 2.f, sf::Color(130, 190, 255));
            } else if (gameState == GameState::Paused) {
                drawCenteredText("PAUSED", 390.f, 5.f, sf::Color(255, 220, 40));
                drawCenteredText("SPACE TO RESUME", 465.f, 2.f, sf::Color::White);
            } else if (gameState == GameState::GameOver) {
                drawCenteredText("GAME OVER", 385.f, 5.f, sf::Color(255, 75, 75));
                drawCenteredText("ENTER TO PLAY AGAIN", 465.f, 2.f, sf::Color::White);
            } else if (gameState == GameState::Won) {
                drawCenteredText("YOU WIN!", 385.f, 5.f, sf::Color(255, 220, 40));
                drawCenteredText("ENTER TO PLAY AGAIN", 465.f, 2.f, sf::Color::White);
            }
        }

        window.display();
    }

    return 0;
}