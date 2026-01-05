#include <SFML/Graphics.hpp>                    // used for images and generating screens
#include <SFML/Audio.hpp>                       // used for implementing audio logic
#include <iostream>                             // basic iostream which we have studied
#include <string>                               // used for displaying text lines (have studied)
#include <vector>                               // used for dynamic arrays which can grow and shrink 
#include <map>                                  // mainly used for the movement of sprite
#include <cstdlib>                              // used for rand function (have studied)
#include <ctime>                                // for real time (have studied)
#include <cmath>                                // for performing mathematical operations (have studied)
#include <fstream>                              // file handling (have studied)
#include <algorithm>                            // used for maths rules like cmath
#include <iomanip>                              // for formatting (studied but no in detail)

using namespace std;
using namespace sf; 

// screen dimensions and map settings
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const int MAP_WIDTH = 20;                        // 800/40 = 20
const int MAP_HEIGHT = 15;                       // 600/40 = 15
const float TILE_SIZE = 40.0f;                   // size of each grid square in pixels
                                             
// sprite sheet settings (to extract exact size of each sprite photo)
const int FRAME_WIDTH = 63;
const int FRAME_HEIGHT = 68;
const float ANIM_SPEED = 0.2f;                   // animation speed

// colors for UI
const Color COLOR_HUD_BG(20, 20, 30, 200);       // background behind the bars
const Color COLOR_BAR_BG(50, 50, 50);            // colour for empty bars
const Color COLOR_UI_BG(30, 30, 40, 245);        // for pop up menus 

// this list has the every possibility in which the game can be in
enum GameState 
{ 
    // main logic
    MENU_MAIN,          // main screen
    MENU_INSTRUCTIONS,  // instruction screen 
    MENU_NAME_INPUT,    // entering name screen
    ROAMING,            // walking around logic
    
    // buildings
    MENU_LIBRARY,       // library screen
    MENU_CAFE,          // cafe screen
    MENU_SEECS,         // SEECS screen
    MENU_S3H,           // S3H screen
    MENU_KHAAPA,        // khaapa screen
    MENU_HBL,           // helipad ground screen
    
    // random events
    MENU_BRAINROT,      // brainrot screen
    MENU_SURPRISE_QUIZ, // surprise quiz screen
    
    // inventory screen
    MENU_INVENTORY, 
    
    // minigames logics
    MINIGAME_QUIZ,      // quiz 
    MINIGAME_REFLEX,    // reflex game
    MINIGAME_MASH,      // smashing game 
    MINIGAME_QTE,       // quiz 

    // ending screens
    GAME_OVER,          // lose Screen
    WIN_SCREEN          // win Screen
};

// directions for sprite's animation
enum AnimDir 
{ 
    DOWN, 
    LEFT, 
    RIGHT, 
    UP
};

// weather states 
enum WeatherState 
{ 
    WEATHER_CLEAR, 
    WEATHER_RAIN, 
    WEATHER_STORM 
}; 

// to hold data for a single quiz question
struct QuizQuestion 
{
    string question;
    string opt1;
    string opt2;
    int correctOption; 
};

// to hold data for items in inventory
struct Item 
{
    string name;
    int type;                                   // 0 = Sanity Item, 1 = GPA Item
    float value;
};

// structure for floating text particles
struct FloatingText 
{
    Text text;
    float lifeTime;                             // how long the text stays
    float speed;                                // how fast then text floats
};

// to centre the text using (x, y) coordinates
void centerText(Text& text, float x, float y) 
{
    FloatRect bounds = text.getLocalBounds(); // gets width and height of the text
    text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f); // calculating the centre of the text
    text.setPosition(x, y); // centres the text 
}

// saves the highest gpa to a text file
void saveHighScore(float gpa) 
{
    float currentHighest = 0.0f;
    ifstream input("highscore.txt");
    if (input >> currentHighest)
    {
        // just reading
    }
    else
    {
        cout << "Can't open the high score file." << endl;
    }
    input.close();

    // Only overwrite if new GPA is higher
    if (gpa > currentHighest) 
    {
        ofstream output("highscore.txt");
        output << gpa;
    }
}

// loads the highest gpa file
float loadHighScore() 
{
    float score = 0.0f;
    ifstream input("highscore.txt");
    if (input >> score) 
        return score;
    return 0.0f;
}

// class of weather system (rain and thunder logic)
class WeatherSystem 
{
public:
    WeatherState currentState; // enum for weather states
    float timer;
    vector <RectangleShape> drops; // list of rain particles (vector <type of thing inside the array> vector name)
    float flashTimer;
    bool isFlashing; // for thunder

    WeatherSystem() 
    {
        currentState = WEATHER_CLEAR;
        timer = 0.0f;
        flashTimer = 0.0f;
        isFlashing = false;
        
        // pre allocating 200 rain drops for performance
        for(int i = 0; i < 200; i++) 
        {
            RectangleShape rain(Vector2f(2, 10)); // makes a thin rectangle
            rain.setFillColor(Color(200, 200, 255, 150)); // set colour to blue 
            rain.setPosition(rand()%WINDOW_WIDTH, rand()%WINDOW_HEIGHT); // generates random position to display
            drops.push_back(rain);
        }
    }

    // updating rain position and weather cycle
    void update(float elapsedTime) 
    {
        timer += elapsedTime;
        
        // randomly changing weather every 20-40 seconds
        if (timer > 20.0f + (rand()%20)) 
        {
            timer = 0;
            int random = rand() % 3;
            if (random == 0) 
            {
                currentState = WEATHER_CLEAR;
            }
            else if (random == 1) 
            {
                currentState = WEATHER_RAIN;
            }
            else 
            {
                currentState = WEATHER_STORM;
            }
        }

        // if raining then move drops down
        if (currentState != WEATHER_CLEAR) 
        {
            for (auto& rainDrop : drops) 
            {
                rainDrop.move(0, 500 * elapsedTime); // moves down by 500 pixel per second

                // if drop hits bottom then reset to top
                if (rainDrop.getPosition().y > WINDOW_HEIGHT) 
                {
                    rainDrop.setPosition(rand()%WINDOW_WIDTH, -10); 
                }
            }
        }

        // thunder logic (random white flashes)
        if (currentState == WEATHER_STORM) 
        {
            if (rand() % 200 == 0) 
            { 
                isFlashing = true;
                flashTimer = 0.1f; // Flash lasts 0.1 seconds
            }
            if (isFlashing) 
            {
                flashTimer -= elapsedTime;
                if (flashTimer <= 0) 
                {
                    isFlashing = false;
                }
            }
        } 
        else 
        {
            isFlashing = false;
        }
    }

    void render(RenderWindow& window) 
    {
        if (currentState != WEATHER_CLEAR) 
        {
            for (const auto& rainDrop : drops) // works like for raindrop in drop (like python) but with the address
            {
                window.draw(rainDrop);
            }
            
            // darken the screen slightly for atmosphere
            RectangleShape storm(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT)); // builds the dark theme by putting a sort of dark paper
            storm.setFillColor(Color(0, 0, 20, 100));
            window.draw(storm);
        }

        if (isFlashing) 
        {
            // bright flash overlay
            RectangleShape lightning(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT)); // builds the bright theme for flash just like storm
            lightning.setFillColor(Color(255, 255, 255, 180));
            window.draw(lightning);
        }
    }
};

// particle system (manages floating text and numbers)
class ParticleSystem 
{
private:
    vector <FloatingText> particles;
    Font* font;

public:
    void pointerToReal(Font* f) // uses pointer to loads so that the program runs smoothly and doesnt load again and again
    { 
        font = f; 
    }

    // creates a new floating text at a position
    void spawn(string message, Color color, Vector2f pos) 
    {
        FloatingText floatingText;
        floatingText.text.setFont(*font);
        floatingText.text.setString(message);
        floatingText.text.setCharacterSize(18); 
        floatingText.text.setStyle(Text::Bold);
        floatingText.text.setFillColor(color);
        floatingText.text.setOutlineColor(Color::Black);
        floatingText.text.setOutlineThickness(1.5f);
        
        FloatRect bounds = floatingText.text.getLocalBounds();
        floatingText.text.setOrigin(bounds.width / 2.0f, bounds.height / 2.0f);
        floatingText.text.setPosition(pos.x, pos.y - 50); // start slightly above

        floatingText.lifeTime = 1.5f; // disappears after 2 seconds
        floatingText.speed = 40.0f;
        particles.push_back(floatingText);
    }

    // updates position and opacity (fade out)
    void update(float elapsedTime) 
    {
        for (auto urnayWalaText = particles.begin(); urnayWalaText != particles.end();) // itterate till particles beging and till they dissappear
        {
            urnayWalaText->lifeTime -= elapsedTime;
            urnayWalaText->text.move(0, -urnayWalaText->speed * elapsedTime); // float Up
            
            // fade out effect using alpha channel
            Color color = urnayWalaText->text.getFillColor();
            if (urnayWalaText->lifeTime < 1.0f) 
            {
                color.a = static_cast <Uint8> (255 * urnayWalaText->lifeTime); // color consists of 4 components so changing its 4th i.e transparency component
                urnayWalaText->text.setFillColor(color);                       // uint8 stands for (unsigned integer 8 bits)
            }

            // remove if time is up
            if (urnayWalaText->lifeTime <= 0) 
            {
                urnayWalaText = particles.erase(urnayWalaText);
            } 
            else 
            {
                ++urnayWalaText;
            }
        }
    }

    void render(RenderWindow& window) 
    {
        for (const auto& p : particles) // p = short form for particles
        {
            window.draw(p.text);
        }
    }
    
    void clear() 
    { 
        particles.clear(); 
    }
};

// handles grid logic and collision logic
class GameMap 
{
private:
    // 0 = Grass (cant walk on this), 1 = Road (Walk), 2 = Wall (cant walk on this), 3 = Central Library, 6 = S3H, 5 = SEECS, 8 = Helipad Ground, 4 = C2, 7 = Khaapa
    int grid[MAP_HEIGHT][MAP_WIDTH] = {
    {2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2},
    {2, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 2},
    {2, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 2},
    {2, 0, 0, 3, 3, 3, 3, 3, 0, 1, 1, 0, 0, 6, 6, 6, 6, 0, 0, 2},
    {2, 0, 0, 3, 3, 3, 1, 1, 1, 1, 1, 1, 1, 1, 6, 6, 6, 0, 0, 2},
    {2, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 2},
    {2, 1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 1, 1, 1, 1, 1, 1, 1, 1, 2},
    {2, 1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 1, 1, 1, 1, 1, 1, 1, 1, 2},
    {2, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 2},
    {2, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 8, 8, 8, 8, 0, 2},
    {2, 0, 0, 0, 5, 5, 5, 0, 0, 1, 1, 0, 1, 1, 8, 0, 0, 0, 0, 2},
    {2, 0, 0, 0, 0, 5, 5, 0, 0, 7, 7, 0, 0, 1, 8, 1, 1, 1, 0, 2},
    {2, 0, 0, 0, 0, 0, 5, 0, 0, 7, 7, 0, 0, 1, 8, 1, 1, 1, 0, 2},
    {2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2},
    {2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2} 
    };

    Texture tMap; // load map
    Sprite sMap; // load map as well
    bool hasMapImg; // check if loaded
    RectangleShape tileShape; // used for tile if map isnt found

public:
    GameMap() : tileShape(Vector2f(TILE_SIZE, TILE_SIZE)) 
    {
        // loading the map image
        hasMapImg = tMap.loadFromFile("resources/nust_map.png");
        if (hasMapImg) 
        {
            sMap.setTexture(tMap); // transfer it to sprite
        }
    }

    void render(RenderWindow& window) 
    {
        if (hasMapImg) 
        {
            window.draw(sMap); // draw the map
        } 
        else 
        {
            // fallback to rendering if image is missing 
            for (int y = 0; y < MAP_HEIGHT; y++) 
            {
                for (int x = 0; x < MAP_WIDTH; x++) 
                {
                    tileShape.setPosition(x * TILE_SIZE, y * TILE_SIZE);
                    int type = grid[y][x];
                    if (type == 0) // set grass to green
                    {
                        tileShape.setFillColor(Color(34, 139, 34)); 
                    }
                    else if (type == 1) // set road to colour grey
                    {
                        tileShape.setFillColor(Color(100, 100, 100)); 
                    }
                    else // set buildings to white
                    {
                        tileShape.setFillColor(Color::White); 
                    }
                    window.draw(tileShape); // draw the map then
                }
            }
        }
    }

    // safety checking if player goes out of bound
    int getTileType(float x, float y) 
    {
        int gridx = (int)(x / TILE_SIZE);
        int gridy = (int)(y / TILE_SIZE);
        if (gridx < 0 || gridx >= MAP_WIDTH || gridy < 0 || gridy >= MAP_HEIGHT) 
        {
            return 2; 
        }
        return grid[gridy][gridx];
    }
    
    // checks collision against non walkable tiles
    bool checkCollision(float x, float y, float radius) // radius is player's size
    {
        // shrinks the body so that the collision is smooth
        float buffer = 4.0f;
        float left = x - radius + buffer;
        float right = x + radius - buffer;
        float top = y - radius + buffer;
        float bottom = y + radius - buffer;

        if (getTileType(left, top) != 1) 
        {
            return true;
        }
        if (getTileType(right, top) != 1) 
        {
            return true;
        }
        if (getTileType(left, bottom) != 1) 
        {
            return true;
        }
        if (getTileType(right, bottom) != 1) 
        {
            return true;
        }
        return false;
    }
};

class Player 
{
public:
    Sprite sprite;
    Texture texture;
    Vector2f pos;
    bool hasTexture;
    string name;
    
    map<AnimDir, vector<IntRect>> anims;
    int frameIndex = 0;
    float frameTimer = 0.0f;
    AnimDir dir = DOWN;

    float gpa = 3.0f;
    int network = 50;
    float sanity = 100.0f;
    int money = 50;
    
    vector<Item> inventory;
    
    int studyStreak = 0; 
    int lastHitTile = 0; // Remembers which building was hit

    Player() 
    {
        if (texture.loadFromFile("resources/sprite.sheet.png")) 
        {
            hasTexture = true;
            sprite.setTexture(texture);
            // Slice sprite sheet into frames
            for (int i = 0; i < 3; i++) 
            {
                anims[DOWN].push_back(IntRect(FRAME_WIDTH * i, FRAME_HEIGHT * 0, FRAME_WIDTH, FRAME_HEIGHT));
                anims[LEFT].push_back(IntRect(FRAME_WIDTH * (i + 4), FRAME_HEIGHT * 2, FRAME_WIDTH, FRAME_HEIGHT));
                anims[RIGHT].push_back(IntRect(FRAME_WIDTH * i, FRAME_HEIGHT * 2, FRAME_WIDTH, FRAME_HEIGHT));
                anims[UP].push_back(IntRect(FRAME_WIDTH * (i + 4), 0, FRAME_WIDTH, FRAME_HEIGHT));
            }
            sprite.setOrigin(FRAME_WIDTH / 2.0f, FRAME_HEIGHT / 2.0f);
            float scale = (TILE_SIZE * 1.5f) / FRAME_HEIGHT;
            sprite.setScale(scale, scale);
        } 
        else 
        {
            hasTexture = false;
        }
        name = "Player";
        reset();
    }

    void reset() 
    {
        pos = Vector2f(400.f, 80.f); 
        gpa = 2.5f; 
        network = 30; 
        sanity = 100.0f; 
        money = 40;
        studyStreak = 0; 
        dir = DOWN;
        lastHitTile = 0;
        inventory.clear();
    }

    // Handles movement, collision, animation, and sanity drain
    void update(float elapsedTime, GameMap& map, bool isBadWeather) 
    {
        lastHitTile = 0;
        float speed = 150.0f;
        bool moving = false;
        float playerRadius = 12.0f;

        // X-Axis Movement
        float dx = 0.0f;
        if (Keyboard::isKeyPressed(Keyboard::A)) { dx = -speed * elapsedTime; moving = true; dir = LEFT; }
        else if (Keyboard::isKeyPressed(Keyboard::D)) { dx = speed * elapsedTime; moving = true; dir = RIGHT; }
        
        if (dx != 0) 
        {
            float nextX = pos.x + dx;
            if (!map.checkCollision(nextX, pos.y, playerRadius)) 
            {
                pos.x = nextX;
            } 
            else 
            {
                // If hit wall, check if urnayWalaText's a building trigger
                float checkX = nextX + (dx > 0 ? playerRadius : -playerRadius);
                int tile = map.getTileType(checkX, pos.y);
                if (tile > 2) lastHitTile = tile;
            }
        }

        // Y-Axis Movement
        float dy = 0.0f;
        if (Keyboard::isKeyPressed(Keyboard::W)) { dy = -speed * elapsedTime; moving = true; dir = UP; }
        else if (Keyboard::isKeyPressed(Keyboard::S)) { dy = speed * elapsedTime; moving = true; dir = DOWN; }

        if (dy != 0) 
        {
            float nextY = pos.y + dy;
            if (!map.checkCollision(pos.x, nextY, playerRadius)) 
            {
                pos.y = nextY;
            } 
            else 
            {
                // If hit wall, check if urnayWalaText's a building trigger
                float checkY = nextY + (dy > 0 ? playerRadius : -playerRadius);
                int tile = map.getTileType(pos.x, checkY);
                if (tile > 2) lastHitTile = tile;
            }
        }

        // Sanity Drain
        if (moving) 
        {
            float drain = 4.0f;
            if (isBadWeather) drain *= 2.0f; 
            sanity -= drain * elapsedTime; 
            if (sanity < 0) sanity = 0;
        }

        // Keep inside screen
        if (pos.x < 20) pos.x = 20; if (pos.x > 780) pos.x = 780;
        if (pos.y < 20) pos.y = 20; if (pos.y > 580) pos.y = 580;

        sprite.setPosition(pos);

        // Update Animation Frame
        if (moving) 
        {
            frameTimer += elapsedTime;
            if (frameTimer >= ANIM_SPEED) 
            {
                frameTimer = 0;
                frameIndex = (frameIndex + 1) % anims[dir].size();
            }
        } 
        else 
        {
            frameIndex = 1; // Stand still
        }
        if (hasTexture) sprite.setTextureRect(anims[dir][frameIndex]);
    }

    void render(RenderWindow& window, Font& font) 
    {
        if (hasTexture) window.draw(sprite);

        // Draw Player Name
        if (!name.empty()) 
        {
            Text nameTag;
            nameTag.setFont(font);
            nameTag.setString(name);
            nameTag.setCharacterSize(14);
            nameTag.setFillColor(Color::Yellow); 
            nameTag.setOutlineColor(Color::Black);
            nameTag.setOutlineThickness(1.0f);
            
            FloatRect bounds = nameTag.getLocalBounds();
            nameTag.setOrigin(bounds.width / 2.0f, bounds.height / 2.0f);
            nameTag.setPosition(pos.x, pos.y - 45); 
            window.draw(nameTag);
        }
    }
};

class NPC 
{
public:
    Sprite sprite;
    Vector2f pos;
    FloatRect patrolArea; 
    string name; 
    
    // Quest info
    string neededItem;
    bool hasQuest;
    bool questCompleted;
    
    map<AnimDir, vector<IntRect>> anims;
    int frameIndex = 0;
    float frameTimer = 0.0f;
    AnimDir dir = DOWN;
    
    // AI state
    float moveTimer = 0.0f;
    float moveDuration = 0.0f;
    float speed = 80.0f; 
    bool isMoving = false;

    NPC(Texture& texture, Vector2f startPos, Color tint, FloatRect area, string npcName, string questNeed = "") 
    {
        sprite.setTexture(texture);
        pos = startPos;
        sprite.setColor(tint);
        patrolArea = area;
        name = npcName;
        neededItem = questNeed;
        hasQuest = !questNeed.empty();
        questCompleted = false;
        
        // Use same frames as player
        for (int i = 0; i < 3; i++) 
        {
            anims[DOWN].push_back(IntRect(FRAME_WIDTH * i, FRAME_HEIGHT * 0, FRAME_WIDTH, FRAME_HEIGHT));
            anims[LEFT].push_back(IntRect(FRAME_WIDTH * (i + 4), FRAME_HEIGHT * 2, FRAME_WIDTH, FRAME_HEIGHT));
            anims[RIGHT].push_back(IntRect(FRAME_WIDTH * i, FRAME_HEIGHT * 2, FRAME_WIDTH, FRAME_HEIGHT));
            anims[UP].push_back(IntRect(FRAME_WIDTH * (i + 4), 0, FRAME_WIDTH, FRAME_HEIGHT));
        }

        sprite.setOrigin(FRAME_WIDTH / 2.0f, FRAME_HEIGHT / 2.0f);
        float scale = (TILE_SIZE * 1.5f) / FRAME_HEIGHT;
        sprite.setScale(scale, scale);
        
        pickNewDirection();
    }

    void pickNewDirection() 
    {
        moveDuration = 1.0f + (rand() % 20) / 10.0f; 
        moveTimer = 0;
        int direction = rand() % 5; // Random direction or idle
        if (direction == 4) isMoving = false;
        else 
        {
            isMoving = true;
            dir = static_cast<AnimDir>(direction);
        }
    }

    void update(float elapsedTime, GameMap& map) 
    {
        moveTimer += elapsedTime;
        if (moveTimer > moveDuration) 
        {
            pickNewDirection();
        }

        if (isMoving) 
        {
            float dx = 0, dy = 0;
            if (dir == LEFT) dx = -speed * elapsedTime;
            if (dir == RIGHT) dx = speed * elapsedTime;
            if (dir == UP) dy = -speed * elapsedTime;
            if (dir == DOWN) dy = speed * elapsedTime;

            float nextX = pos.x + dx;
            float nextY = pos.y + dy;
            float npcRadius = 12.0f;

            bool insidePatrol = patrolArea.contains(nextX, nextY);

            // Only move if inside patrol area AND not hitting wall
            if (insidePatrol && !map.checkCollision(nextX, nextY, npcRadius)) 
            {
                pos.x = nextX;
                pos.y = nextY;
            } 
            else 
            {
                pickNewDirection(); // Turn around
            }

            frameTimer += elapsedTime;
            if (frameTimer >= ANIM_SPEED) 
            {
                frameTimer = 0;
                frameIndex = (frameIndex + 1) % anims[dir].size();
            }
        } 
        else 
        {
            frameIndex = 1; 
        }

        sprite.setPosition(pos);
        sprite.setTextureRect(anims[dir][frameIndex]);
    }

    void render(RenderWindow& window, Font& font) 
    {
        window.draw(sprite);
        
        Text nameTag;
        nameTag.setFont(font);
        nameTag.setString(name);
        nameTag.setCharacterSize(14);
        nameTag.setFillColor(Color::White);
        nameTag.setOutlineColor(Color::Black);
        nameTag.setOutlineThickness(1.0f);
        
        FloatRect bounds = nameTag.getLocalBounds();
        nameTag.setOrigin(bounds.width / 2.0f, bounds.height / 2.0f);
        nameTag.setPosition(pos.x, pos.y - 45); 
        window.draw(nameTag);

        // Quest Icon (!)
        if (hasQuest && !questCompleted) 
        {
             Text q; q.setFont(font); q.setString("!");
             q.setCharacterSize(24); q.setFillColor(Color::Yellow);
             q.setOutlineColor(Color::Black); q.setOutlineThickness(1);
             q.setPosition(pos.x - 5, pos.y - 70);
             window.draw(q);
        }
    }
};

class Game 
{
public:
    RenderWindow window;
    Font font;
    Clock dtClock;
    Clock animClock;
    Clock soundTimer; 
    
    // Sub-Systems
    Player player;
    GameMap map;
    ParticleSystem particles;
    WeatherSystem weather; 
    vector<NPC> npcs;
    Texture npcTexture;
    Texture hinaTexture;
    Texture menuBgTexture; // NEW: Menu BG
    Sprite menuBgSprite;
    Texture endBgTexture;
    Sprite endBgSprite;
    
    // State Data
    GameState state;
    int menuSelection = 0; 
    float timeRemaining;
    float semesterDuration = 90.0f;
    float highScore;
    string messageLog;
    string playerNameInput;
    
    // Cheat Codes
    string cheatBuffer;

    // Dialogue Data
    NPC* currentInteractingNPC = nullptr;
    bool showDialog = false;
    string dialogText;
    
    float randomEventTimer = 0.0f;
    float nextRandomEventTime;
    
    // Mini-Game Data
    float mgTimer = 0.0f; 
    int mgScore = 0;        
    int mgTarget = 0;       
    string mgQuestionStr; 
    string mgOpt1;
    string mgOpt2;
    float reflexPos = 0.0f; 
    float reflexSpeed = 400.0f; 
    bool reflexDir = true; 
    bool quizHasPrize = false;
    
    char qteKey;
    float qteTimeLimit = 0.0f;
    int qteStage = 0;
    string qteMsg;

    vector<QuizQuestion> quizPool;
    QuizQuestion currentQuestion;

    Music bgMusic;
    SoundBuffer sbSuccess, sbFail;
    Sound sndSuccess, sndFail;

    Game() : window(VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Campus Chaos!") 
    {
        window.setFramerateLimit(60);
        if (!font.loadFromFile("resources/ARIAL.TTF")) cerr << "Font Error\n";
        
        particles.pointerToReal(&font);
        
        // Load Menu Background
        if (menuBgTexture.loadFromFile("resources/menu_background.png")) 
        {
            menuBgSprite.setTexture(menuBgTexture);
            // Scale to fit window
            float scaleX = (float)WINDOW_WIDTH / menuBgTexture.getSize().x;
            float scaleY = (float)WINDOW_HEIGHT / menuBgTexture.getSize().y;
            menuBgSprite.setScale(scaleX, scaleY);
        }

        if (bgMusic.openFromFile("resources/background_music.wav")) 
        {
            bgMusic.setLoop(true); bgMusic.setVolume(30); bgMusic.play();
        }
        if (sbSuccess.loadFromFile("resources/success.wav")) 
        { 
            sndSuccess.setBuffer(sbSuccess); 
            sndSuccess.setVolume(40); 
        }
        if (sbFail.loadFromFile("resources/fail.wav")) 
        { 
            sndFail.setBuffer(sbFail); 
        }

        // Load the image (Make sure you have a photo named "end_background.png" in resources!)
        if (endBgTexture.loadFromFile("resources/end_screen.png")) 
        {
            endBgSprite.setTexture(endBgTexture);
    
            // Scale it to fit the window (800x600) strictly
            float scaleX = (float)WINDOW_WIDTH / endBgTexture.getSize().x;
            float scaleY = (float)WINDOW_HEIGHT / endBgTexture.getSize().y;
            endBgSprite.setScale(scaleX, scaleY);
    
            // Optional: Make it slightly dark so white text pops out
            endBgSprite.setColor(Color(200, 200, 200, 255)); 
        }
        
        // Load NPC Textures
        bool hasNpcTex = npcTexture.loadFromFile("resources/npc_sheet.png");
        bool hasHinaTex = hinaTexture.loadFromFile("resources/hina_sheet.png");
        Texture& aliTex = hasNpcTex ? npcTexture : player.texture;
        Texture& hinaTex = hasHinaTex ? hinaTexture : (hasNpcTex ? npcTexture : player.texture);
        
        // Create NPCs
        if (player.hasTexture || hasNpcTex || hasHinaTex) 
        {
            Color aliColor = hasNpcTex ? Color::White : Color(200, 255, 200);
            npcs.emplace_back(aliTex, Vector2f(100, 300), aliColor, FloatRect(40, 280, 320, 50), "Ali", "Chai"); 
            
            Color hinaColor = hasHinaTex ? Color::White : (hasNpcTex ? Color::White : Color(255, 255, 200));
            npcs.emplace_back(hinaTex, Vector2f(600, 300), hinaColor, FloatRect(440, 280, 320, 50), "Hina", "Cheat Sheet"); 
        }

        // Initialize Quiz
        quizPool = {
            {"int* p; What is p?", "Pointer", "Value", 1},
            {"Correct way to delete ptr?", "delete ptr;", "remove ptr;", 1},
            {"5 / 2 in integer math?", "2", "2.5", 1},
            {"Time complexity of Bubble Sort?", "O(n^2)", "O(n)", 1},
            {"Private members are accessible?", "Inside Class", "Everywhere", 1},
            {"Base class for streams?", "ios", "stream", 1},
            {"Size of char in C++?", "1 byte", "2 bytes", 1},
            {"Loop that runs at least once?", "do-while", "while", 1},
            {"Symbol for destructor?", "~", "#", 1},
            {"Logical AND operator?", "&&", "&", 1},
            {"Who invented C++?", "Stroustrup", "Gosling", 1},
            {"Is C++ OOP?", "Yes", "No", 1},
            {"Standard vector header?", "<vector>", "<array>", 1},
            {"Comment syntax?", "//", "/*/", 1},
            {"Static var lifetime?", "Program", "Function", 1},
            {"Does const modify value?", "No", "Yes", 1},
            {"Index of 1st element?", "0", "1", 1},
            {"Return type of main?", "int", "void", 1},
            {"Terminate string with?", "Null", "Space", 1},
            {"File input stream?", "ifstream", "ofstream", 1}
        };

        state = MENU_MAIN;
        timeRemaining = semesterDuration;
        messageLog = "Welcome to NUST! Semester 1";
        nextRandomEventTime = 15.0f + (rand() % 15);
        highScore = loadHighScore();
    }

    void run() 
    {
        while (window.isOpen()) 
        {
            float elapsedTime = dtClock.restart().asSeconds();
            // Stop clapping sound after 1 sec
            if (sndSuccess.getStatus() == Sound::Playing && soundTimer.getElapsedTime().asSeconds() > 1.0f) 
            {
                sndSuccess.stop();
            }
            processEvents(elapsedTime);
            update(elapsedTime);
            render();
        }
    }

private:
    void processEvents(float elapsedTime) 
    {
        Event event;
        while (window.pollEvent(event)) 
        {
            if (event.type == Event::Closed) 
            {
                window.close();
            }
            
            // Mouse Click Handling
            if (event.type == Event::MouseButtonPressed) 
            {
                if (event.mouseButton.button == Mouse::Left) 
                {
                    // Clicking in game menu options
                    if (state != ROAMING && state != GAME_OVER && state != WIN_SCREEN && state != MENU_MAIN && state != MENU_INSTRUCTIONS && state != MENU_NAME_INPUT && state != MENU_INVENTORY) 
                    {
                        int mx = event.mouseButton.x;
                        int my = event.mouseButton.y;
                        if (mx > 150 && mx < 650) 
                        {
                            if (my > 240 && my < 290) handleMenuInput(Keyboard::Num1);
                            else if (my > 290 && my < 340) handleMenuInput(Keyboard::Num2);
                        }
                    }
                }
            }

            // Keyboard Handling per State
            if (state == MENU_MAIN) 
            {
                if (event.type == Event::KeyPressed) 
                {
                    if (event.key.code == Keyboard::Up) 
                    {
                        menuSelection--;
                        if (menuSelection < 0) menuSelection = 2;
                    } 
                    else if (event.key.code == Keyboard::Down) 
                    {
                        menuSelection++;
                        if (menuSelection > 2) menuSelection = 0;
                    } 
                    else if (event.key.code == Keyboard::Enter) 
                    {
                        if (menuSelection == 0) 
                        {
                             state = MENU_NAME_INPUT;
                             playerNameInput = "";
                        } 
                        else if (menuSelection == 1) 
                        {
                             state = MENU_INSTRUCTIONS;
                        } 
                        else if (menuSelection == 2) 
                        {
                             window.close();
                        }
                    }
                }
                // Mouse for Main Menu
                if (event.type == Event::MouseButtonPressed) 
                {
                    int my = event.mouseButton.y;
                    if (my > 330 && my < 370) { state = MENU_NAME_INPUT; playerNameInput = ""; }
                    else if (my > 380 && my < 420) state = MENU_INSTRUCTIONS;
                    else if (my > 430 && my < 470) window.close();
                }
            }
            else if (state == MENU_INSTRUCTIONS) 
            {
                 if (event.type == Event::KeyPressed && event.key.code == Keyboard::Escape) 
                 {
                      state = MENU_MAIN;
                 }
            }
            else if (state == MENU_NAME_INPUT) 
            {
                if (event.type == Event::TextEntered) 
                {
                    if (event.text.unicode == '\b') 
                    {
                        if (!playerNameInput.empty()) playerNameInput.pop_back();
                    }
                    else if (event.text.unicode < 128 && event.text.unicode > 31) 
                    {
                        if (playerNameInput.length() < 12) 
                        {
                            playerNameInput += static_cast<char>(event.text.unicode);
                        }
                    }
                }
                if (event.type == Event::KeyPressed && event.key.code == Keyboard::Enter) 
                {
                    if (!playerNameInput.empty()) 
                    {
                        resetGame();
                        player.name = playerNameInput;
                        state = ROAMING;
                        if (bgMusic.getStatus() != Music::Playing) bgMusic.play();
                    }
                }
            }
            else if (state == MENU_INVENTORY) 
            {
                if (event.type == Event::KeyPressed && event.key.code == Keyboard::I) 
                {
                    state = ROAMING; 
                }
                if (event.type == Event::KeyPressed) 
                {
                    int idx = event.key.code - Keyboard::Num1;
                    if (idx >= 0 && idx < player.inventory.size()) 
                    {
                        Item item = player.inventory[idx];
                        if (item.type == 0) 
                        { 
                             player.sanity += item.value;
                             msg("Used " + item.name, Color::Green);
                        } 
                        else 
                        { 
                             player.gpa += item.value;
                             msg("Used " + item.name, Color::Yellow);
                        }
                        player.inventory.erase(player.inventory.begin() + idx);
                        sndSuccess.play(); soundTimer.restart();
                        capStats();
                    }
                }
            }
            else if (state >= MINIGAME_QUIZ && state <= MINIGAME_QTE) 
            {
                 handleMiniGameInput(event);
            }
            else if (state != ROAMING && state != GAME_OVER && state != WIN_SCREEN && event.type == Event::KeyPressed) 
            {
                if (event.key.code == Keyboard::Escape) 
                {
                    state = ROAMING; // NEW: Escape key closes menu
                } 
                else 
                {
                    handleMenuInput(event.key.code);
                }
            }
            else if (state == ROAMING) 
            {
                if (event.type == Event::KeyPressed) 
                {
                    if (event.key.code == Keyboard::Escape)
                    {
                        if (showDialog) 
                        {
                            showDialog = false; // Close the dialog!
                        }          
                    }
                    // Cheat Codes
                    if (event.key.code >= Keyboard::A && event.key.code <= Keyboard::Z) 
                    {
                          cheatBuffer += static_cast<char>('A' + (event.key.code - Keyboard::A));
                          if (cheatBuffer.length() > 10) cheatBuffer = cheatBuffer.substr(cheatBuffer.length() - 10);
                          checkCheats();
                    }
                    if (event.key.code == Keyboard::I) state = MENU_INVENTORY;
                    if (event.key.code == Keyboard::E) interactWithNPC();
                }
            }
            else if ((state == GAME_OVER || state == WIN_SCREEN) && event.type == Event::KeyPressed && event.key.code == Keyboard::R) 
            {
                state = MENU_MAIN;
            }
        }
    }
    
    void checkCheats() 
    {
        if (cheatBuffer.find("CASH") != string::npos) 
        {
            player.money += 1000; msg("CHEAT: CASH!", Color::Yellow); cheatBuffer = ""; sndSuccess.play();
        }
        if (cheatBuffer.find("PASS") != string::npos) 
        {
            player.gpa = 4.0f; msg("CHEAT: GPA Max!", Color::Yellow); cheatBuffer = ""; sndSuccess.play();
        }
        if (cheatBuffer.find("HEAL") != string::npos) 
        {
            player.sanity = 100.0f; msg("CHEAT: Sanity Max!", Color::Green); cheatBuffer = ""; sndSuccess.play();
        }
    }

    void interactWithNPC() 
    {
        if (showDialog) 
        { 
            showDialog = false; 
            return; 
        }
        
        float interactDist = 50.0f;
        for (auto& npc : npcs) 
        {
            float dx = player.pos.x - npc.pos.x;
            float dy = player.pos.y - npc.pos.y;
            float dist = sqrt(dx*dx + dy*dy);
            
            if (dist < interactDist) 
            {
                currentInteractingNPC = &npc;
                showDialog = true;
                
                if (npc.hasQuest && !npc.questCompleted) 
                {
                    bool hasItem = false;
                    int itemIdx = -1;
                    for (size_t i=0; i < player.inventory.size(); i++) 
                    {
                        if (player.inventory[i].name == npc.neededItem) 
                        {
                            hasItem = true; itemIdx = i; break;
                        }
                    }
                    if (hasItem) 
                    {
                        player.inventory.erase(player.inventory.begin() + itemIdx);
                        npc.questCompleted = true;
                        player.money += 100; player.network += 20;
                        dialogText = "Thank you! Here is $100.";
                        msg("Quest Complete!", Color::Green); sndSuccess.play();
                    } 
                    else 
                    {
                        dialogText = "Hey! Can you bring me " + npc.neededItem + "?\nCheck the Cafe or Shop.";
                    }
                } 
                else if (npc.questCompleted) 
                {
                    dialogText = "Thanks again for the help!";
                } 
                else 
                {
                    int r = rand()%3;
                    if(r==0) dialogText = "Calculus is so hard...";
                    else if(r==1) dialogText = "I need sleep.";
                    else dialogText = "Nice weather today.";
                }
                break; 
            }
        }
    }

    void startQuiz(bool prize = false) 
    {
        state = MINIGAME_QUIZ;
        quizHasPrize = prize;
        mgTimer = 10.0f; 
        int idx = rand() % quizPool.size();
        currentQuestion = quizPool[idx];
        mgTarget = currentQuestion.correctOption;
    }

    void startReflex() 
    {
        state = MINIGAME_REFLEX;
        mgTimer = 5.0f; 
        reflexPos = 0.0f;
        reflexDir = true;
    }

    void startMash() 
    {
        state = MINIGAME_MASH;
        mgTimer = 5.0f; 
        mgScore = 50;     
    }

    void startQTE() 
    {
        state = MINIGAME_QTE;
        qteStage = 0;
        nextQTEKey();
    }

    void nextQTEKey() 
    {
        qteTimeLimit = 1.0f; 
        int k = rand() % 4;
        if (k==0) { qteKey = 'W'; }
        else if (k==1) { qteKey = 'A'; }
        else if (k==2) { qteKey = 'S'; }
        else { qteKey = 'D'; }
        qteMsg = "PRESS: " + string(1, qteKey);
    }

    void handleMiniGameInput(Event event) 
    {
        if (state == MINIGAME_QUIZ && event.type == Event::KeyPressed) 
        {
            int choice = 0;
            if (event.key.code == Keyboard::Num1) choice = 1;
            if (event.key.code == Keyboard::Num2) choice = 2;

            if (choice != 0) 
            {
                if (choice == mgTarget) 
                {
                    player.gpa += 0.05f; 
                    player.studyStreak++; 
                    float mult = 1.0f + (player.studyStreak * 0.1f);
                    player.gpa += 0.02f * mult; 
                    string feedback = "Correct! Streak x" + to_string(player.studyStreak);
                    if (quizHasPrize) 
                    {
                        player.money += 50;
                        feedback += " +$50";
                    }
                    msg(feedback, Color::Green); 
                    sndSuccess.play(); soundTimer.restart();
                } 
                else 
                {
                    player.gpa -= 0.1f; player.sanity -= 20;
                    player.studyStreak = 0; 
                    msg("Wrong! Streak Reset.", Color::Red); sndFail.play();
                }
                state = ROAMING;
                capStats();
            }
        }
        else if (state == MINIGAME_REFLEX && event.type == Event::KeyPressed && event.key.code == Keyboard::Space) 
        {
            if (reflexPos > 175 && reflexPos < 225) 
            {
                player.sanity += 30; player.network += 10;
                player.studyStreak = 0; 
                msg("Perfect Shot! Sanity++", Color::Green); sndSuccess.play(); soundTimer.restart();
            } 
            else 
            {
                player.sanity -= 20;
                msg("Missed! Embarrassing...", Color::Red); sndFail.play();
            }
            state = ROAMING;
            capStats();
        }
        else if (state == MINIGAME_MASH && event.type == Event::KeyPressed && event.key.code == Keyboard::Space) 
        {
            mgScore += 5; 
            if (mgScore > 100) mgScore = 100;
        }
        else if (state == MINIGAME_QTE && event.type == Event::KeyPressed) 
        {
            char pressed = ' ';
            if (event.key.code == Keyboard::W) pressed = 'W';
            else if (event.key.code == Keyboard::A) pressed = 'A';
            else if (event.key.code == Keyboard::S) pressed = 'S';
            else if (event.key.code == Keyboard::D) pressed = 'D';

            if (pressed == qteKey) 
            {
                qteStage++;
                if (qteStage >= 5) 
                { 
                    player.gpa += 0.15f; player.money += 50;
                    player.studyStreak++; 
                    msg("Bug Fixed! +$50 Streak++", Color::Yellow); sndSuccess.play(); soundTimer.restart();
                    state = ROAMING;
                } 
                else 
                {
                    nextQTEKey();
                }
            } 
            else if (pressed != ' ') 
            {
                player.sanity -= 15;
                player.studyStreak = 0; 
                msg("Syntax Error! Failed.", Color::Red); sndFail.play();
                state = ROAMING;
            }
        }
    }

    void updateMiniGames(float elapsedTime) 
    {
        if (state == MINIGAME_QUIZ) 
        {
            mgTimer -= elapsedTime;
            if (mgTimer <= 0) 
            {
                player.gpa -= 0.05f; player.sanity -= 15;
                player.studyStreak = 0;
                msg("Time's Up! Streak Lost.", Color::Red); sndFail.play();
                state = ROAMING;
                capStats();
            }
        }
        else if (state == MINIGAME_REFLEX) 
        {
            if (reflexDir) reflexPos += reflexSpeed * elapsedTime; else reflexPos -= reflexSpeed * elapsedTime;
            if (reflexPos > 400) { reflexPos = 400; reflexDir = false; }
            if (reflexPos < 0) { reflexPos = 0; reflexDir = true; }
            mgTimer -= elapsedTime;
            if (mgTimer <= 0) 
            {
                player.sanity -= 15;
                msg("Too slow...", Color::Red); sndFail.play();
                state = ROAMING;
                capStats();
            }
        }
        else if (state == MINIGAME_MASH) 
        {
            mgTimer -= elapsedTime;
            mgScore -= 12 * elapsedTime; 
            if (mgScore <= 0) 
            {
                player.sanity -= 20; player.gpa -= 0.2f;
                player.studyStreak = 0;
                msg("Consumed by Rot...", Color::Red); sndFail.play();
                state = ROAMING;
            }
            if (mgTimer <= 0) 
            {
                player.sanity += 20;
                msg("Resisted the Rot!", Color::Green); sndSuccess.play(); soundTimer.restart();
                state = ROAMING;
            }
        }
        else if (state == MINIGAME_QTE) 
        {
            qteTimeLimit -= elapsedTime;
            if (qteTimeLimit <= 0) 
            {
                player.sanity -= 15;
                player.studyStreak = 0;
                msg("Timed Out! Bug persists.", Color::Red); sndFail.play();
                state = ROAMING;
            }
        }
    }

    void handleMenuInput(Keyboard::Key key) 
    {
        bool selected = false; 
        bool isAcademic = false;

        // --- ACADEMIC TASKS ---
        if (state == MENU_LIBRARY) 
        {
            if (key == Keyboard::Num1) { startQuiz(false); selected = true; isAcademic = true; } 
            else if (key == Keyboard::Num2) 
            { 
                player.gpa += 0.02f; player.network += 5; player.sanity -= 15.0f; 
                msg("Group Study Fun!", Color::Cyan); sndSuccess.play(); soundTimer.restart();
                selected = true; isAcademic = true;
            }
        }
        else if (state == MENU_SEECS) 
        {
            if (key == Keyboard::Num1) { startQuiz(true); selected = true; isAcademic = true; } 
            else if (key == Keyboard::Num2) 
            { 
                startQTE(); selected = true; isAcademic = true;
            }
        }
        // --- NON-ACADEMIC TASKS ---
        else if (state == MENU_HBL) 
        { 
             if (key == Keyboard::Num1) { startReflex(); selected = true; } 
             else if (key == Keyboard::Num2) 
             { 
                player.sanity += 10; msg("Touched Grass.", Color::Green); 
                selected = true; 
            }
        }
        else if (state == MENU_S3H) 
        { 
            if (key == Keyboard::Num1) { startMash(); selected = true; }
            else if (key == Keyboard::Num2) 
            { 
                player.network += 10; player.sanity -= 20; msg("Won Debate.", Color::Cyan); 
                selected = true; 
            }
        }
        else if (state == MENU_CAFE) 
        {
            if (key == Keyboard::Num1) 
            { 
                if (player.money >= 10) 
                { 
                    player.money-=10; 
                    player.inventory.push_back({"Chai", 0, 30.0f});
                    msg("Bought Chai! [I]", Color::Green); sndSuccess.play(); soundTimer.restart(); 
                } 
                else { msg("No Money!", Color::Red); sndFail.play(); } selected=true; 
            } else if (key == Keyboard::Num2) 
            { 
                player.network+=10; player.sanity+=10; msg("Tea spilt.", Color::Magenta); sndSuccess.play(); soundTimer.restart(); selected=true; 
            }
        }
        else if (state == MENU_KHAAPA) 
        {
            if (key == Keyboard::Num1) 
            { 
                if (player.money >= 20) 
                { 
                    player.money-=20; 
                    player.inventory.push_back({"Energy Drink", 0, 40.0f});
                    msg("Bought Drink! [I]", Color::Cyan); 
                } 
                else { msg("Too Poor!", Color::Red); sndFail.play(); } selected=true; 
            } else if (key == Keyboard::Num2) 
            { 
                if (player.money >= 50) 
                { 
                    player.money-=50; 
                    player.inventory.push_back({"Cheat Sheet", 1, 0.3f});
                    msg("Bought Cheat! [I]", Color::Green); 
                } 
                else { msg("Too Poor!", Color::Red); sndFail.play(); } selected=true; 
            }
        }
        // EVENTS
        else if (state == MENU_BRAINROT) 
        { 
            if (key == Keyboard::Num1) 
            { 
                 player.sanity-=20; player.gpa+=0.02f; 
                 msg("Responsible.", Color::White); selected=true; isAcademic=true;
            } else if (key == Keyboard::Num2) 
            { 
                 startMash(); selected=true; 
            }
        }
        else if (state == MENU_SURPRISE_QUIZ) 
        { 
            if (key == Keyboard::Num1) 
            { 
                 player.sanity-=20; player.gpa+=0.02f; msg("Passed.", Color::White); selected=true; isAcademic=true;
            } else if (key == Keyboard::Num2) 
            { 
                 if (rand()%2==0) { player.gpa+=0.2f; msg("AI Saved You!", Color::Green); sndSuccess.play(); soundTimer.restart(); isAcademic=true; } 
                 else { player.gpa-=0.2f; msg("Gemini Failed! GPA Dropped.", Color::Red); sndFail.play(); } selected=true;
            }
        }
        
        if (selected && state != ROAMING && state < MINIGAME_QUIZ) 
        {
            state = ROAMING;
            capStats();
        }
    }

    void update(float elapsedTime) 
    {
        if (state == ROAMING) 
        {
            player.update(elapsedTime, map, weather.currentState != WEATHER_CLEAR); 
            particles.update(elapsedTime);
            weather.update(elapsedTime); 
            for (auto& npc : npcs) npc.update(elapsedTime, map);
            
            if (player.lastHitTile != 0) 
            {
                if (player.lastHitTile == 3) state = MENU_LIBRARY;
                else if (player.lastHitTile == 4) state = MENU_CAFE;
                else if (player.lastHitTile == 5) state = MENU_SEECS;
                else if (player.lastHitTile == 6) state = MENU_S3H;
                else if (player.lastHitTile == 7) state = MENU_KHAAPA;
                else if (player.lastHitTile == 8) state = MENU_HBL;
            }

            timeRemaining -= elapsedTime;
            randomEventTimer += elapsedTime;
            if (randomEventTimer > nextRandomEventTime) 
            {
                triggerRandomEvent();
                randomEventTimer = 0.0f; nextRandomEventTime = 15.0f + (rand() % 15);
            }
            if (timeRemaining <= 0) state = WIN_SCREEN;
            if (player.sanity <= 0) state = GAME_OVER;
        }
        else if (state >= MINIGAME_QUIZ && state <= MINIGAME_QTE) 
        {
            updateMiniGames(elapsedTime);
        }
    }

    void msg(string text, Color c) 
    {
        messageLog = text;
        particles.spawn(text, c, player.pos);
    }

    void resetGame() 
    {
        player.reset();
        timeRemaining = semesterDuration;
        particles.clear();
        messageLog = "Semester Started. Good Luck.";
        randomEventTimer = 0.0f;
    }

    void capStats() 
    {
        float maxGpa = 4.0f;
        if (player.sanity < 30) maxGpa = 2.0f; 

        if (player.sanity > 100) player.sanity = 100;
        if (player.gpa > maxGpa) player.gpa = maxGpa;
        if (player.gpa < 0.0f) player.gpa = 0.0f;
    }

    void triggerRandomEvent() 
    {
        if (rand() % 2 == 0) 
        {
            state = MENU_BRAINROT; 
        } 
        else 
        {
            state = MENU_SURPRISE_QUIZ; 
        }
        sndFail.play(); 
    }
    
    // --- GUI HELPERS ---
    void drawRoundedRect(float x, float y, float width, float height, Color color) 
    {
        float radius = height / 2.0f;
        CircleShape left(radius); left.setPosition(x, y); left.setFillColor(color);
        CircleShape right(radius); right.setPosition(x + width - radius*2, y); right.setFillColor(color);
        RectangleShape body(Vector2f(width - radius*2, height)); 
        body.setPosition(x + radius, y); body.setFillColor(color);
        
        window.draw(left); window.draw(right); window.draw(body);
    }

    // --- GUI RENDERING ---
    void renderHUD() 
    {
        RectangleShape bar(Vector2f(WINDOW_WIDTH, 60));
        bar.setFillColor(COLOR_HUD_BG);
        window.draw(bar);

        drawProgressBar(20, 10, player.sanity, 100, Color::Green, "Sanity");
        drawProgressBar(220, 10, player.gpa * 25, 100, Color::Yellow, "GPA " + to_string(player.gpa).substr(0,3));
        drawProgressBar(420, 10, player.network, 100, Color::Cyan, "Network");

        Text txt; txt.setFont(font); txt.setCharacterSize(18); txt.setFillColor(Color::White);
        txt.setString("$" + to_string(player.money)); txt.setPosition(650, 10); window.draw(txt);
        txt.setString(to_string((int)timeRemaining) + "s"); txt.setPosition(740, 10); window.draw(txt);
        
        txt.setString(messageLog); txt.setPosition(20, 570); txt.setFillColor(Color::Cyan); window.draw(txt);
        
        // MOVED STREAK TO BOTTOM RIGHT
        if (player.studyStreak > 0) 
        {
             Text st; st.setFont(font); st.setString("STREAK: " + to_string(player.studyStreak));
             st.setCharacterSize(20); st.setFillColor(Color::Red); st.setStyle(Text::Bold);
             FloatRect sb = st.getLocalBounds();
             st.setPosition(WINDOW_WIDTH - sb.width - 20, WINDOW_HEIGHT - 40); 
             window.draw(st);
        }
        
        // Interaction Prompt
        // Check distance to any NPC
        for(auto& npc : npcs) 
        {
             float dx = player.pos.x - npc.pos.x;
             float dy = player.pos.y - npc.pos.y;
             if (sqrt(dx*dx + dy*dy) < 50) 
             {
                 Text p; p.setFont(font); p.setString("[E] Talk");
                 p.setCharacterSize(16); p.setFillColor(Color::White); p.setOutlineColor(Color::Black); p.setOutlineThickness(1);
                 p.setPosition(player.pos.x + 20, player.pos.y - 40);
                 window.draw(p);
                 break;
             }
        }
        
        Text hint; hint.setFont(font); hint.setString("[I] Inventory");
        hint.setCharacterSize(14); hint.setFillColor(Color::White);
        hint.setPosition(700, 35); window.draw(hint);
    }

    void drawProgressBar(float x, float y, float val, float max, Color c, string label) 
    {
        drawRoundedRect(x, y + 20, 150, 20, COLOR_BAR_BG);
        if (val > 0)
            drawRoundedRect(x, y + 20, 150 * (val / max), 20, c);
        
        int pct = (int)((val / max) * 100);
        Text pTxt; pTxt.setFont(font); pTxt.setString(to_string(pct) + "%");
        pTxt.setCharacterSize(12); pTxt.setFillColor(Color::Black);
        pTxt.setPosition(x + 60, y + 22);
        window.draw(pTxt);

        Text txt; txt.setFont(font); txt.setString(label); txt.setCharacterSize(14);
        txt.setPosition(x, y); window.draw(txt);
    }

    void renderDayNightCycle() 
    {
        float alpha = 0;
        if (player.sanity < 30) 
        {
             alpha = 50 + (int)(30 * sin(animClock.getElapsedTime().asSeconds() * 5)); 
             RectangleShape red(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
             red.setFillColor(Color(50, 0, 0, alpha));
             window.draw(red);
        } 
        else if (timeRemaining < 30) 
        {
            alpha = (30 - timeRemaining) * 5; 
            if (alpha > 150) alpha = 150;
            RectangleShape dark(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
            dark.setFillColor(Color(0, 0, 50, (Uint8)alpha));
            window.draw(dark);
        }
    }
    
    void renderInventory() 
    {
        RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
        overlay.setFillColor(Color(0,0,0,200)); window.draw(overlay);
        
        Text t; t.setFont(font); t.setString("INVENTORY"); 
        t.setCharacterSize(30); t.setFillColor(Color::Yellow); 
        centerText(t, 400, 100); window.draw(t);
        
        if (player.inventory.empty()) 
        {
            t.setString("Empty..."); t.setFillColor(Color::White); 
            centerText(t, 400, 300); window.draw(t);
        } 
        else 
        {
            for (size_t i = 0; i < player.inventory.size(); ++i) 
            {
                string itemStr = to_string(i+1) + ". " + player.inventory[i].name;
                t.setString(itemStr); t.setCharacterSize(20); t.setFillColor(Color::White);
                t.setPosition(300, 200 + i * 30);
                window.draw(t);
            }
            t.setString("Press 1-9 to Use, I to Close"); t.setCharacterSize(16); t.setFillColor(Color::Cyan);
            centerText(t, 400, 500); window.draw(t);
        }
    }

    void renderMiniGame() 
    {
        RectangleShape box(Vector2f(500, 300));
        box.setOrigin(250, 150); box.setPosition(WINDOW_WIDTH/2, WINDOW_HEIGHT/2);
        box.setFillColor(Color(20, 20, 30, 240)); box.setOutlineThickness(3); box.setOutlineColor(Color::White);
        window.draw(box);
        
        if (state == MINIGAME_QUIZ) 
        {
            Text t; t.setFont(font); t.setString("CODING QUIZ"); t.setCharacterSize(30); t.setPosition(300, 180); window.draw(t);
            t.setString(currentQuestion.question); t.setCharacterSize(24); t.setFillColor(Color::Yellow); t.setPosition(200, 230); window.draw(t);
            t.setString("1. " + currentQuestion.opt1 + "\n2. " + currentQuestion.opt2); t.setCharacterSize(20); t.setFillColor(Color::White); t.setPosition(250, 300); window.draw(t);
            t.setString(to_string((int)mgTimer) + "s"); t.setPosition(400, 400); window.draw(t);
        }
        else if (state == MINIGAME_REFLEX) 
        {
            Text t; t.setFont(font); t.setString("PRESS SPACE IN GREEN!"); t.setCharacterSize(30); t.setPosition(250, 180); window.draw(t);
            // Bar Background
            RectangleShape bar(Vector2f(400, 30)); bar.setPosition(200, 300); bar.setFillColor(Color(50,50,50)); window.draw(bar);
            // Green Zone
            RectangleShape green(Vector2f(50, 30)); green.setPosition(375, 300); green.setFillColor(Color::Green); window.draw(green);
            // Cursor
            RectangleShape cur(Vector2f(10, 40)); cur.setPosition(200 + reflexPos, 295); cur.setFillColor(Color::Red); window.draw(cur);
        }
        else if (state == MINIGAME_MASH) 
        {
            Text t; t.setFont(font); 
            t.setString("SPAM SPACE TO RESIST!"); 
            t.setCharacterSize(30); 
            t.setFillColor(Color::Red); 
            t.setPosition(220, 180); 
            window.draw(t);

            // Progress Bar
            RectangleShape bg(Vector2f(400, 30)); 
            bg.setPosition(200, 300); 
            bg.setFillColor(Color::Black); 
            window.draw(bg);

            RectangleShape fill(Vector2f(400 * (mgScore/100.0f), 30)); 
            fill.setPosition(200, 300); 
            fill.setFillColor(Color::Magenta); 
            window.draw(fill);
            t.setString("Resist..."); 
            t.setPosition(350, 350); 
            window.draw(t);
            t.setString(to_string((int)mgTimer) + "s"); 
            t.setPosition(400, 400); window.draw(t);
        }
        else if (state == MINIGAME_QTE) 
        {
            Text t; 
            t.setFont(font); 
            t.setString("QUICK! PRESS KEY:"); 
            t.setCharacterSize(30); 
            t.setFillColor(Color::Yellow); 
            t.setPosition(280, 180); window.draw(t);
            t.setString(qteMsg); 
            t.setCharacterSize(50); 
            t.setFillColor(Color::White); 
            t.setStyle(Text::Bold); 
            t.setPosition(380, 250); 
            window.draw(t);

            t.setCharacterSize(20); 
            t.setString("Time: " + to_string(qteTimeLimit).substr(0,3)); 
            t.setPosition(380, 350); 
            window.draw(t);
        }
    }

    void renderPopup() 
    {
        string title = "MENU", o1 = "Opt 1", o2 = "Opt 2";
        bool isAlert = false;
        if (state == MENU_LIBRARY) 
        { 
            title = "LIBRARY"; 
            o1 = "Coding Quiz (Win GPA)"; 
            o2 = "Group Study (Net++)";
        }
        else if (state == MENU_CAFE) 
        { 
            title = "C1 CAFE"; 
            o1 = "Drink Chai ($10)"; 
            o2 = "Gossip (Net++)"; 
        }
        else if (state == MENU_SEECS) 
        { 
            title = "SEECS LAB"; 
            o1 = "Debug QTE (Prize $50)"; 
            o2 = "Do Lab (Safe)"; 
        }
        else if (state == MENU_S3H) 
        { 
            title = "S3H SHEDS"; 
            o1 = "Brain Rot Challenge"; 
            o2 = "Debate Club"; 
        }
        else if (state == MENU_KHAAPA) 
        { 
            title = "KHAAPA"; 
            o1 = "Energy Drink ($20)"; 
            o2 = "Cheat Sheet ($50)"; 
        }
        else if (state == MENU_HBL) 
        { 
            title = "HBL GROUND"; 
            o1 = "Reflex Game (Sport)"; 
            o2 = "Touch Grass"; 
        }
        else if (state == MENU_BRAINROT) 
        { 
            title = "BRAIN ROT ALERT!"; 
            o1 = "Lock In (Safe)"; 
            o2 = "Doomscroll (Risk)"; 
            isAlert = true; 
        }
        else if (state == MENU_SURPRISE_QUIZ) 
        { 
            title = "SURPRISE QUIZ!"; 
            o1 = "Attempt (Safe)"; 
            o2 = "Use Gemini (Risk)"; 
            isAlert=true; 
        }

        RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
        overlay.setFillColor(Color(0,0,0,150)); window.draw(overlay);
        RectangleShape box(Vector2f(500, 300));
        box.setOrigin(250, 150); box.setPosition(WINDOW_WIDTH/2, WINDOW_HEIGHT/2);
        box.setFillColor(isAlert ? Color(40, 20, 20) : Color(30, 30, 40)); 
        box.setOutlineThickness(3); box.setOutlineColor(isAlert ? Color::Red : Color::White);
        window.draw(box);

        Text t; 
        t.setFont(font); 
        t.setString(title); 
        t.setCharacterSize(30); 
        t.setFillColor(isAlert ? Color::Red : Color::Yellow); 
        t.setStyle(Text::Bold);
        FloatRect b = t.getLocalBounds(); 
        t.setOrigin(b.width/2, b.height/2); 
        t.setPosition(400, 190); 
        window.draw(t);
        
        t.setCharacterSize(20); 
        t.setFillColor(Color::White); 
        t.setStyle(Text::Regular);
        t.setString("1. " + o1); 
        t.setOrigin(0,0); 
        t.setPosition(180, 260); 
        window.draw(t);
        
        t.setString("2. " + o2); 
        t.setPosition(180, 310); 
        window.draw(t);
        
        t.setString("[ESC to Cancel]"); 
        t.setCharacterSize(14); 
        t.setFillColor(Color::Cyan);
        centerText(t, 400, 400); 
        window.draw(t);
    }
    
    void renderNameInputMenu() 
    {
        VertexArray grad(Quads, 4);
        grad[0].position = Vector2f(0, 0); grad[0].color = Color(20, 20, 50);
        grad[1].position = Vector2f(800, 0); grad[1].color = Color(20, 20, 50);
        grad[2].position = Vector2f(800, 600); grad[2].color = Color(5, 5, 20);
        grad[3].position = Vector2f(0, 600); grad[3].color = Color(5, 5, 20);
        window.draw(grad);
        Text t; 
        t.setFont(font);
        t.setString("ENTER YOUR NAME:"); 
        t.setCharacterSize(36); 
        t.setFillColor(Color::Yellow); 
        t.setStyle(Text::Bold); 
        centerText(t, 400, 200); 
        window.draw(t);
        RectangleShape box(Vector2f(400, 50));
        box.setOrigin(200, 25); 
        box.setPosition(400, 300);
        box.setFillColor(Color(50, 50, 60)); 
        box.setOutlineThickness(2); 
        box.setOutlineColor(Color::White); 
        window.draw(box);
        Text nameTxt; nameTxt.setFont(font); 
        nameTxt.setString(playerNameInput + "_"); 
        nameTxt.setCharacterSize(24); 
        nameTxt.setFillColor(Color::White); 
        centerText(nameTxt, 400, 300); window.draw(nameTxt);
        t.setString("Press ENTER to Confirm"); 
        t.setCharacterSize(20); 
        t.setFillColor(Color::Cyan); 
        centerText(t, 400, 400); 
        window.draw(t);
    }
    
    void renderInstructions() 
    {
        RectangleShape bg(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT)); bg.setFillColor(Color(10, 10, 20)); window.draw(bg);
        Text t; t.setFont(font); t.setFillColor(Color::White);
        
        t.setString("HOW TO PLAY"); t.setCharacterSize(40); t.setStyle(Text::Bold); t.setFillColor(Color::Yellow);
        centerText(t, 400, 80); window.draw(t);
        
        string info = 
            "Controls:\n"
            "WASD - Move Character\n"
            "1, 2 - Interact with Menus\n"
            "SPACE - Mini-game Actions\n"
            "E - Talk to Students\n"
            "ESC - Cancel Menu / Back\n\n"
            "Goal:\n"
            "Survive the semester! Keep your GPA high and\n"
            "Sanity/Network balanced. Avoid Burnout!\n\n"
            "Tips:\n"
            "- Moving and Studying drains Sanity.\n"
            "- Visit C1 Cafe to recharge.\n"
            "- Win money at SEECS or HBL Ground.";
            
        t.setString(info); 
        t.setCharacterSize(20); 
        t.setFillColor(Color::White); 
        t.setStyle(Text::Regular);
        FloatRect b = t.getLocalBounds(); 
        t.setOrigin(b.width/2, 0); 
        t.setPosition(400, 150);
        window.draw(t);
        
        t.setString("Press ESC to Return"); 
        t.setCharacterSize(18); 
        t.setFillColor(Color::Cyan);
        centerText(t, 400, 550); window.draw(t);
    }

    void renderMainMenu() 
    {
        if (menuBgTexture.getSize().x > 0) 
        {
             window.draw(menuBgSprite);
        } 
        else 
        {
            // Fallback Gradient if image missing
            VertexArray grad(Quads, 4);
            grad[0].position = Vector2f(0, 0); 
            grad[0].color = Color(50, 50, 100);
            grad[1].position = Vector2f(800, 0); 
            grad[1].color = Color(50, 50, 100);
            grad[2].position = Vector2f(800, 600); 
            grad[2].color = Color(10, 10, 30);
            grad[3].position = Vector2f(0, 600); 
            grad[3].color = Color(10, 10, 30);
            window.draw(grad);
        }

        Text t; 
        t.setFont(font);
        
        vector< string> opts = {"START GAME", "INSTRUCTIONS", "EXIT"};
        for(int i = 0; i < 3; i++) 
        {
            t.setString(opts[i]); 
            t.setCharacterSize(24);
            if (i == menuSelection) 
            { 
                t.setFillColor(Color::Cyan); 
                t.setStyle(Text::Bold | Text::Underlined); 
                Text arrow; arrow.setFont(font); 
                arrow.setString(">"); 
                arrow.setCharacterSize(24); 
                arrow.setFillColor(Color::Cyan);
                FloatRect b = t.getLocalBounds();
                arrow.setPosition(400 - b.width/2 - 30, 400 + i*50 - 15); 
                window.draw(arrow);
            }
            else 
            { 
                t.setFillColor(Color(150, 150, 150)); 
                t.setStyle(Text::Regular); 
            }
            centerText(t, 400, 400 + i*50);
            window.draw(t);
        }
    }

    void renderEndScreen() 
    {
        // If the texture loaded successfully, draw the photo
        if (endBgTexture.getSize().x > 0)
        {
            window.draw(endBgSprite);
            RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
            overlay.setFillColor(Color(0, 0, 0, 150)); // Black with 150 Alpha
            window.draw(overlay);
        }
        else
        {
            // Fallback: If image failed to load, draw the old black background
            RectangleShape bg(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
            bg.setFillColor(Color(0, 0, 0, 220));
            window.draw(bg);
        }

        Text t; 
        t.setFont(font); 
        
        string rank = "F";
        string title = "Expelled";
        Color c = Color::Red;
        
        if (player.gpa >= 3.9) 
        { 
            rank = "A+"; 
            title = "Absolute Academic Weapon"; 
            c = Color::Cyan; 
        }
        else if (player.gpa >= 3.5) 
        { 
            rank = "A"; 
            title = "Dean's List"; 
            c = Color::Green; 
        }
        else if (player.gpa >= 3.0) 
        { 
            rank = "B"; 
            title = "Average Survivor"; 
            c = Color::Yellow; 
        }
        else if (player.gpa >= 2.0) 
        { 
            rank = "C"; 
            title = "Barely Passed"; 
            c = Color(255, 165, 0); 
        }
        
        if (state == WIN_SCREEN) 
        { 
            t.setString("SEMESTER PASSED!"); 
            t.setFillColor(Color::Green); 
        } 
        else 
        { 
            t.setString("YOU BURNT OUT."); 
            t.setFillColor(Color::Red); 
        }
        
        t.setCharacterSize(32); 
        t.setStyle(Text::Bold);
        centerText(t, 400, 170); 
        window.draw(t);
        
        t.setString("RANK: " + rank); 
        t.setCharacterSize(32); 
        t.setFillColor(c); 
        centerText(t, 400, 260); 
        window.draw(t);
        
        t.setString(title); 
        t.setCharacterSize(32); 
        centerText(t, 400, 320); 
        window.draw(t);

        string stats = "Final GPA: " + to_string(player.gpa).substr(0,4) + "\nMoney: $" + to_string(player.money);
        t.setString(stats); 
        t.setCharacterSize(25); 
        t.setFillColor(Color::White);
        centerText(t, 400, 430); 
        window.draw(t);

        t.setString("Press R to Restart"); 
        t.setCharacterSize(20); 
        t.setFillColor(Color::Cyan);
        centerText(t, 400, 500); 
        window.draw(t);
    }
    
    // --- MAIN RENDER FUNCTION ---
    void render() 
    {
        window.clear(Color::Black);
        if (state == MENU_MAIN) 
        {
            renderMainMenu();
        }
        else if (state == MENU_INSTRUCTIONS) 
        {
            renderInstructions(); 
        }
        else if (state == MENU_NAME_INPUT) 
        {
            renderNameInputMenu();
        }
        else if (state == WIN_SCREEN || state == GAME_OVER) 
        {
            renderEndScreen();
        }
        else 
        {
            map.render(window);
            for (auto& npc : npcs) npc.render(window, font);
            player.render(window, font); 
            particles.render(window);
            renderDayNightCycle(); 
            weather.render(window); 
            renderHUD();
            
            // Dialog
            if (showDialog) 
            {
                RectangleShape box(Vector2f(600, 100));
                box.setOrigin(300, 50); 
                box.setPosition(400, 500);
                box.setFillColor(Color(0,0,0,200)); 
                box.setOutlineThickness(2); 
                box.setOutlineColor(Color::White);
                window.draw(box);
                
                Text dialog; 
                dialog.setFont(font);
                dialog.setString(dialogText);
                dialog.setCharacterSize(18); 
                dialog.setFillColor(Color::White);
                dialog.setPosition(120, 470);
                window.draw(dialog);
                
                Text name; 
                name.setFont(font); 
                name.setString(currentInteractingNPC->name);
                name.setCharacterSize(20); 
                name.setFillColor(Color::Yellow); 
                name.setStyle(Text::Bold);
                name.setPosition(120, 420); // Name above dialog
                window.draw(name);
                
                Text hint; 
                hint.setFont(font); 
                hint.setString("[ESC to Close]");
                hint.setCharacterSize(12); 
                hint.setFillColor(Color::Cyan);
                hint.setPosition(600, 530);
                window.draw(hint);
            }
            
            if (state == MENU_INVENTORY) 
            {
                renderInventory(); 
            }
            else if (state >= MINIGAME_QUIZ && state <= MINIGAME_QTE) 
            {
                renderMiniGame();
            }
            else if (state != ROAMING) 
            {
                renderPopup();
            }
        }
        window.display();
    }
};

int main() 
{
    Game game;
    game.run();
    return 0;
}