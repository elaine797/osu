#include "raylib.h"
#include "stdio.h"
#include <stdlib.h>
#include <string.h>

// Maximum number of circles that can be active at once
#define MAX_ACTIVE_CIRCLES 50

// Active circle structure for circles currently on screen
typedef struct {
    Vector2 position;
    float outline;
    int hitObjectIndex;  // Reference to beatmap hit object
    bool active;
} ActiveCircle;

// Beatmap structure for reading osu! files
typedef struct {
    int x;
    int y;
    int time;        // ms
    int type;        
    bool spawned;
    bool hit;
} HitObject;

typedef struct {
    HitObject *hitObjects;
    int hitObjectCount;
    int currentIndex;
    float startTime;
    bool playing;
    char audioFile[256];
    float circleSize;
    float approachRate;
} Beatmap;

// Function declarations
void DrawCenteredText(const char *text, int yPos, int fontSize, Color color);
Beatmap LoadBeatmap(const char *filename);
void UnloadBeatmap(Beatmap *map);
float GetCircleRadius(float circleSize);
int GetApproachTime(float approachRate);

// Draw centered text 
void DrawCenteredText(const char *text, int yPos, int fontSize, Color color){
    int textWidth = MeasureText(text, fontSize);
    int xPos = (GetScreenWidth()-textWidth)/2;
    DrawText(text, xPos, yPos, fontSize, color);
}

// Load beatmap from .osu file
Beatmap LoadBeatmap(const char *filename) {
    Beatmap map = {0};
    FILE *file = fopen(filename, "r");
    
    if (!file) {
        printf("ERROR: Could not open %s\n", filename);
        return map;
    }
    
    char line[1024];
    char currentSection[64] = "";
    int capacity = 200;
    
    map.hitObjects = malloc(sizeof(HitObject) * capacity);
    map.currentIndex = 0;
    map.playing = false;
    map.circleSize = 4.0f;
    map.approachRate = 5.0f;
    strcpy(map.audioFile, "");
    
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = 0;
        
        if (line[0] == '[') {
            sscanf(line, "[%63[^]]", currentSection);
            continue;
        }
        
        // Read audio filename
        if (strcmp(currentSection, "General") == 0) {
            if (strncmp(line, "AudioFilename:", 14) == 0) {
                strcpy(map.audioFile, line + 15);
            }
        }
        
        // Read difficulty settings
        if (strcmp(currentSection, "Difficulty") == 0) {
            if (strncmp(line, "CircleSize:", 11) == 0)
                map.circleSize = atof(line + 12);
            if (strncmp(line, "ApproachRate:", 13) == 0)
                map.approachRate = atof(line + 14);
        }
        
        // Read hit objects
        if (strcmp(currentSection, "HitObjects") == 0 && strlen(line) > 0) {
            if (map.hitObjectCount >= capacity) {
                capacity *= 2;
                map.hitObjects = realloc(map.hitObjects, sizeof(HitObject) * capacity);
            }
            
            HitObject *obj = &map.hitObjects[map.hitObjectCount];
            int type;
            sscanf(line, "%d,%d,%d,%d", &obj->x, &obj->y, &obj->time, &type);
            
            // Only use circles (type & 1)
            if (type & 1) {
                obj->spawned = false;
                obj->hit = false;
                map.hitObjectCount++;
            }
        }
    }
    
    fclose(file);
    printf("Loaded %d circles from beatmap\n", map.hitObjectCount);
    printf("Circle Size: %.1f, Approach Rate: %.1f\n", map.circleSize, map.approachRate);
    
    return map;
}

// Free beatmap memory
void UnloadBeatmap(Beatmap *map) {
    if (map->hitObjects) {
        free(map->hitObjects);
        map->hitObjects = NULL;
    }
    map->hitObjectCount = 0;
}

// Calculate circle radius based on CircleSize (CS)
float GetCircleRadius(float circleSize) {
    // CS 0 = 128px, CS 10 = 32px
    float radius = (128.0f - 12.8f * circleSize) / 2.0f;
    return radius * 0.75f; // Scale for 960x540 screen
}

// Calculate approach time based on ApproachRate (AR)
int GetApproachTime(float approachRate) {
    // AR 0 = 1800ms, AR 10 = 450ms
    if (approachRate <= 5) {
        return (int)(1800.0f - 120.0f * approachRate);
    } else {
        return (int)(1200.0f - 150.0f * (approachRate - 5.0f));
    }
}

int main(void){
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    const int screenWidth = 960, screenHeight = 540;
    const float outlineSpd = 0.75f;
    const Color outlineColor = {255, 215, 0, 200}, ballColor = {255, 255, 0, 230};
    int ballThickness = 3, currentFps, score = 0, ballclicked = 0;
    int windowWidth = screenWidth+100, windowHeight = screenHeight+100;
    //float ballOutline = 0;
    bool pauseGame = false, pauseTimeSet = false, gameStart = false, PreGame = true;
    double runtime, pauseTime = 0, usertime, starttime = 0;
    
    // Active circles array (for multiple circles)
    ActiveCircle activeCircles[MAX_ACTIVE_CIRCLES];
    for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
        activeCircles[i].active = false;
    }
    
    // Beatmap variables
    Beatmap beatmap = {0};
    int randomMode = 0; // 0 = beatmap mode, 1 = random mode
    float ballSize = 60.0f;
    float outlineSize = ballSize * 1.5f;
    int totalCircles = 20;
    
    InitWindow(windowWidth, windowHeight, "OSU DEMO");
    InitAudioDevice();
    
    // Load beatmap
    //beatmap = LoadBeatmap("resources/2165225 natori - Absolute Zero (TV Size)/natori - Absolute Zero (TV Size) (Kyouren) [Normal].osu");
    beatmap = LoadBeatmap("resources/68893 Yiruma & Skullee - River Flows In You (A Love Note)/Yiruma & Skullee - River Flows In You (A Love Note) (h3k1ru) [Love Note].osu");
    
    if (beatmap.hitObjectCount > 0) {
        // Use beatmap mode
        randomMode = 0;
        ballSize = GetCircleRadius(beatmap.circleSize);
        outlineSize = ballSize * 1.5f;
        totalCircles = beatmap.hitObjectCount;
        printf("Beatmap mode enabled - %d circles\n", totalCircles);
    } else {
        // Fall back to random mode
        randomMode = 1;
        ballSize = 60.0f;
        outlineSize = ballSize * 1.5f;
        totalCircles = 20;
        printf("Random mode enabled - %d circles\n", totalCircles);
    }
    
    // Load background
    //Image image = LoadImage("resources/2165225 natori - Absolute Zero (TV Size)/95858789.png");
    Image image = LoadImage("resources/68893 Yiruma & Skullee - River Flows In You (A Love Note)/bg.png");
    ImageResize(&image, windowWidth, windowHeight);
    Texture2D background = LoadTextureFromImage(image);
    UnloadImage(image);
    
    SetTargetFPS(60);
    //Music backgroundMusic = LoadMusicStream("resources/2165225 natori - Absolute Zero (TV Size)/op.ogg");
    Music backgroundMusic = LoadMusicStream("resources/68893 Yiruma & Skullee - River Flows In You (A Love Note)/track.mp3");
    SetMusicVolume(backgroundMusic, 0.7f);
    
    // Game variables for random mode
    int ballCount = 0;
    int lastSpawnTime = 0;
    
    while(!WindowShouldClose()){
        runtime = GetTime();
        currentFps = GetFPS();
        UpdateMusicStream(backgroundMusic);
        
        BeginDrawing();
        
        // Draw background
        DrawTexture(background, 0, 0, (Color){50,50,50,255});
        DrawText(TextFormat("FPS = %d fps", currentFps), (float)screenWidth-120.0f, 10.0f, 20, WHITE);
        DrawText(TextFormat("runtime=%.2f s", runtime), (float)screenWidth-120.0f, 30.0f, 20, WHITE);
        
        if (PreGame){
            // Menu screen
            DrawCenteredText("CLICK CIRCLES",(float)((screenHeight/2)-200.0f), 50, WHITE);
            
            int rectangleWidth = 120, rectangleHeight = 50;
            Vector2 rectanglePosition = {
                (float)((windowWidth-rectangleWidth)/2), 300.0f};
            Vector2 rectangleSize = {rectangleWidth, rectangleHeight};
            DrawRectangleV(rectanglePosition, rectangleSize, YELLOW);
            DrawCenteredText("PLAY", 310.0f, 30, BLACK);
            
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                Rectangle buttonRect = {
                    rectanglePosition.x,
                    rectanglePosition.y,
                    rectangleSize.x,
                    rectangleSize.y};
                    
                if (CheckCollisionPointRec(mousePosition, buttonRect)){
                    PreGame = false;
                    gameStart = true;
                    starttime = GetTime();
                    PlayMusicStream(backgroundMusic);
                    
                    if (beatmap.hitObjectCount > 0) {
                        beatmap.playing = true;
                        beatmap.startTime = GetTime();
                    }
                }
            }
        }
        else if (randomMode == 0 && beatmap.hitObjectCount > 0) {
            // BEATMAP MODE - Multiple circles
            float currentTime = (float)(GetTime() - beatmap.startTime);
            float currentTimeMs = currentTime * 1000.0f;
            
            // Spawn circles based on beatmap times (spawn all that are due)
            for (int i = beatmap.currentIndex; i < beatmap.hitObjectCount; i++) {
                if (!beatmap.hitObjects[i].spawned && currentTimeMs >= beatmap.hitObjects[i].time) {
                    // Find an empty slot in active circles
                    int slot = -1;
                    for (int j = 0; j < MAX_ACTIVE_CIRCLES; j++) {
                        if (!activeCircles[j].active) {
                            slot = j;
                            break;
                        }
                    }
                    
                    if (slot != -1) {
                        // Spawn the circle
                        beatmap.hitObjects[i].spawned = true;
                        activeCircles[slot].position = (Vector2){(float)beatmap.hitObjects[i].x+200, (float)beatmap.hitObjects[i].y+200};
                        activeCircles[slot].outline = outlineSize;
                        activeCircles[slot].hitObjectIndex = i;
                        activeCircles[slot].active = true;
                        beatmap.currentIndex = i + 1;
                    } else {
                        printf("WARNING: No active circle slots available!\n");
                        break;
                    }
                }
            }
            
            // Update all active circles (shrink outlines)
            for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                if (activeCircles[i].active) {
                    activeCircles[i].outline -= outlineSpd;
                    
                    // Check if circle is missed (outline shrunk below ball size)
                    if (activeCircles[i].outline < ballSize) {
                        int objIndex = activeCircles[i].hitObjectIndex;
                        if (objIndex >= 0 && objIndex < beatmap.hitObjectCount) {
                            beatmap.hitObjects[objIndex].hit = true;
                        }
                        activeCircles[i].active = false;
                        ballclicked++;
                    }
                }
            }
            
            // Draw all active circles
            for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                if (activeCircles[i].active) {
                    // Draw circle
                    DrawCircleV(activeCircles[i].position, ballSize, ballColor);
                    // Draw outline
                    for (int t = 0; t < ballThickness; t++){
                        DrawCircleLinesV(activeCircles[i].position, activeCircles[i].outline + t, outlineColor);
                    }
                }
            }
            
            // Handle clicks - check all active circles
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                
                // Check circles from last to first (to hit top-most first)
                for (int i = MAX_ACTIVE_CIRCLES - 1; i >= 0; i--) {
                    if (activeCircles[i].active) {
                        if (CheckCollisionPointCircle(mousePosition, activeCircles[i].position, ballSize)) {
                            // Calculate accuracy
                            float accuracy = (activeCircles[i].outline - ballSize) / (outlineSize - ballSize);
                            if (accuracy <= 0.2f){
                                score += 300;
                                printf("300! Perfect hit!\n");
                            } else {
                                score += 50;
                                printf("50! Hit!\n");
                            }
                            
                            // Mark as hit
                            int objIndex = activeCircles[i].hitObjectIndex;
                            if (objIndex >= 0 && objIndex < beatmap.hitObjectCount) {
                                beatmap.hitObjects[objIndex].hit = true;
                            }
                            activeCircles[i].active = false;
                            ballclicked++;
                            break; // Only hit one circle per click
                        }
                    }
                }
            }
            
            // Check if beatmap is complete
            bool allHit = true;
            for (int i = 0; i < beatmap.hitObjectCount; i++) {
                if (beatmap.hitObjects[i].spawned && !beatmap.hitObjects[i].hit) {
                    allHit = false;
                    break;
                }
            }
            
            if (allHit && beatmap.currentIndex >= beatmap.hitObjectCount) {
                pauseGame = true;
                pauseTime = GetTime();
                StopMusicStream(backgroundMusic);
            }
            
            // Draw UI
            DrawText(TextFormat("Score: %d", score), 10, 10, 24, WHITE);
            DrawText(TextFormat("Circles: %d/%d", ballclicked, beatmap.hitObjectCount), 10, 40, 20, WHITE);
            //DrawText(TextFormat("Active: %d", getActiveCount()), 10, 70, 16, WHITE);
            DrawText(TextFormat("Time: %.1fs", currentTime), 10, 95, 16, WHITE);
            
            // Progress bar
            float progress = (float)ballclicked / beatmap.hitObjectCount;
            DrawRectangle(0, windowHeight - 10, windowWidth, 5, DARKGRAY);
            DrawRectangle(0, windowHeight - 10, (int)(windowWidth * progress), 5, GREEN);
        }
        else if (randomMode == 1) {
            // RANDOM MODE - Multiple circles
            float currentTimeMs = (float)((GetTime() - starttime) * 1000.0f);
            
            // Spawn random circles (one every 500ms)
            if (!pauseGame && gameStart && (int)currentTimeMs > lastSpawnTime + 500) {
                if (ballCount < totalCircles) {
                    int slot = -1;
                    for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                        if (!activeCircles[i].active) {
                            slot = i;
                            break;
                        }
                    }
                    
                    if (slot != -1) {
                        activeCircles[slot].position = (Vector2){
                            (float)GetRandomValue(outlineSize, screenWidth - outlineSize),
                            (float)GetRandomValue(outlineSize, screenHeight - outlineSize)
                        };
                        activeCircles[slot].outline = outlineSize;
                        activeCircles[slot].active = true;
                        activeCircles[slot].hitObjectIndex = -1;
                        ballCount++;
                        lastSpawnTime = (int)currentTimeMs;
                    }
                } else {
                    // All circles spawned, wait for them to be hit
                    bool allInactive = true;
                    for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                        if (activeCircles[i].active) {
                            allInactive = false;
                            break;
                        }
                    }
                    if (allInactive && !pauseGame) {
                        pauseGame = true;
                        pauseTimeSet = true;
                        pauseTime = GetTime();
                        StopMusicStream(backgroundMusic);
                    }
                }
            }
            
            // Update all active circles
            for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                if (activeCircles[i].active) {
                    activeCircles[i].outline -= outlineSpd;
                    
                    if (activeCircles[i].outline < ballSize) {
                        activeCircles[i].active = false;
                        ballclicked++;
                    }
                }
            }
            
            // Draw all active circles
            for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                if (activeCircles[i].active) {
                    DrawCircleV(activeCircles[i].position, ballSize, ballColor);
                    for (int t = 0; t < ballThickness; t++){
                        DrawCircleLinesV(activeCircles[i].position, activeCircles[i].outline + t, outlineColor);
                    }
                }
            }
            
            // Handle clicks
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                
                for (int i = MAX_ACTIVE_CIRCLES - 1; i >= 0; i--) {
                    if (activeCircles[i].active) {
                        if (CheckCollisionPointCircle(mousePosition, activeCircles[i].position, ballSize)) {
                            float accuracy = (activeCircles[i].outline - ballSize) / (outlineSize - ballSize);
                            if (accuracy <= 0.2f){
                                score += 300;
                            } else {
                                score += 50;
                            }
                            activeCircles[i].active = false;
                            ballclicked++;
                            break;
                        }
                    }
                }
            }
            
            DrawText(TextFormat("Score: %d", score), 10, 10, 24, WHITE);
            DrawText(TextFormat("Circles: %d/%d", ballclicked, totalCircles), 10, 40, 20, WHITE);
            //DrawText(TextFormat("Active: %d", getActiveCount()), 10, 70, 16, WHITE);
        }
        
        // Game over screen
        if(pauseGame && (runtime - pauseTime > 0.05)){
            usertime = pauseTime - starttime;
            
            int requiredPass = (randomMode == 0) ? beatmap.hitObjectCount/2 : totalCircles/2;
            
            if(ballclicked >= requiredPass){
                ClearBackground(GREEN);
                DrawCenteredText("ROUND PASSED", 100.0f, 50, BLACK);
            }
            else{
                ClearBackground(RED);
                DrawCenteredText("ROUND FAILED", 100.0f, 50, BLACK);
            }
            
            int total = (randomMode == 0) ? beatmap.hitObjectCount : totalCircles;
            DrawText(TextFormat("Circles clicked = %d/%d", ballclicked, total), 5, 0, 20, BLACK);
            DrawText(TextFormat("SCORE = %d", score), 5, 40, 20, BLACK);
            DrawText(TextFormat("Time Record = %.1f s", (float)usertime), 5, 20, 20, BLACK);
            
            int rectangleWidth = 220, rectangleHeight = 100;
            Vector2 rectanglePosition = {
                (float)((windowWidth-rectangleWidth)/2), 300.0f};
            Vector2 rectangleSize = {rectangleWidth, rectangleHeight};
            DrawRectangleV(rectanglePosition, rectangleSize, YELLOW);
            DrawCenteredText("CONTINUE", 340.0f, 30, BLACK);
            
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                Rectangle buttonRect = {
                    rectanglePosition.x,
                    rectanglePosition.y,
                    rectangleSize.x,
                    rectangleSize.y};
                    
                if (CheckCollisionPointRec(mousePosition, buttonRect)){
                    // Reset everything
                    ballclicked = 0;
                    score = 0;
                    ballCount = 0;
                    pauseGame = false;
                    pauseTimeSet = false;
                    gameStart = false;
                    PreGame = true;
                    
                    // Reset active circles
                    for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                        activeCircles[i].active = false;
                    }
                    
                    if (randomMode == 0 && beatmap.hitObjectCount > 0) {
                        // Reset beatmap
                        for (int i = 0; i < beatmap.hitObjectCount; i++) {
                            beatmap.hitObjects[i].spawned = false;
                            beatmap.hitObjects[i].hit = false;
                        }
                        beatmap.currentIndex = 0;
                        beatmap.playing = false;
                    }
                    
                    lastSpawnTime = 0;
                }
            }
        }
        
        EndDrawing();
    }
    
    // Cleanup
    UnloadTexture(background);
    UnloadMusicStream(backgroundMusic);
    UnloadBeatmap(&beatmap);
    CloseAudioDevice();
    CloseWindow();
    
    return 0;
}
