#include "raylib.h"
#include "stdio.h"
#include <stdlib.h>
#include <string.h>
/*
HOW TO PLAY THE GAME (myattempt at osu)
step 1 Hover over the circles with mouse cursor
step 2 press Z on the keyboard on click circles at the right timing
tip Make sure to click circles in the order they spawn!

fail condition
user misses more than half of generated circles.

CREDITS
All beatmap resources can be obtained from https://osu.ppy.sh/beatmapsets?m=-1 (osu! official website)

Facade mapped by miraie & blackwinterwells https://osu.ppy.sh/beatmapsets/1320542#osu/2744710
Rockefeller street mapped by Getter Jaani https://osu.ppy.sh/beatmapsets/33842#osu/111104
Harumachi Clover mapped by Will Stetson https://osu.ppy.sh/beatmapsets/859783#osu/1801936

*/









//YELLOW {255, 215, 0, 200},PURPLE {211,211,255,230}
//convert jpg to png
//python -c "from PIL import Image; Image.open('bg.jpg').save('bg.png')" 
/*
low priority
logic is a bit off when circles overlap
need to implement sliders
combo system?
*/



// Maximum number of circles that can be active at once
#define MAX_ACTIVE_CIRCLES 50

//for circles currently on screen
typedef struct {
    Vector2 position;
    float outline;
    int hitObjectIndex;  // reference to beatmap hit object
    bool active;
} ActiveCircle;

// beatmap structure for osu files
typedef struct {
    int x;
    int y;
    int time;        
    int type;        
    bool spawned;
    bool hit;
} HitObject;

typedef struct {
    HitObject *hitObjects;
    int hitObjectCount;
    int currentIndex;
    float startTime, approachRate;
    bool playing;
    char audioFile[256];
    float circleSize;
} Beatmap;


void DrawCenteredText(const char *text, int yPos, int fontSize, Color color);
Beatmap LoadBeatmap(const char *filename);
void UnloadBeatmap(Beatmap *map);
float GetCircleRadius(float circleSize);

// Draw centered text 
void DrawCenteredText(const char *text, int yPos, int fontSize, Color color){
    int textWidth = MeasureText(text, fontSize);
    int xPos = (GetScreenWidth()-textWidth)/2;
    DrawText(text, xPos, yPos, fontSize, color);
}

//beatmap selection
// void SelectBeatmap(int mapChoice, char *difficulty){
//     if (mapChoice == 1){
//         Music backgroundMusic = LoadMusicStream("resources/Absolute Zero/track.ogg");
//         Image image = LoadImage("resources/Absolute Zero/bg.png");
//         if (difficulty == "easy"){
//             Beatmap beatmap = LoadBeatmap("resources/Absolute Zero/[EASY].osu");
//         }

//         else if (difficulty == "normal"){
//             Beatmap beatmap = LoadBeatmap("resources/Absolute Zero/[NORMAL].osu");
//         }
        
//         else if (difficulty == "hard"){
//             Beatmap beatmap = LoadBeatmap("resources/Absolute Zero/[HARD].osu");
//         }

//     }

    // else if (mapChoice == 2){
    //     Music backgroundMusic = LoadMusicStream("resources/River Flows In You/track.mp3");
    //     Image image = LoadImage("resources/River Flows In You/bg.png");
    //     if (difficulty == "easy"){
    //         Beatmap beatmap = LoadBeatmap("resources/River Flows In You/[EASY].osu");
    //     }

    //     else if (difficulty == "normal"){
    //         Beatmap beatmap = LoadBeatmap("resources/River Flows In You/[NORMAL].osu");
    //     }
        
    //     else if (difficulty == "hard"){
    //         Beatmap beatmap = LoadBeatmap("resources/River Flows In You/[HARD].osu");
    //     }
    //     return beatmap, image, backgroundMusic;

    // }
    

// }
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
    map.circleSize = 3.0f;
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
    return radius * 0.75f; 
}

// Calculate approach time based on ApproachRate (AR)
int GetApproachTime(float approachRate) {
    if (approachRate <= 5) {
        return (int)(1800.0f - 120.0f * approachRate);
    } else {
        return (int)(1200.0f - 150.0f * (approachRate - 5.0f));
    }
}

int main(void){
    //anti-aliasing to make circle edges smooth
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    const int screenWidth = 960, screenHeight = 540;
    const float outlineSpd = 0.5f;
    Color outlineColor = {211, 211, 255, 230}, circleColor = {255, 255, 0, 230};
    int circleThickness = 3, currentFps, score = 0, count3 = 0, count2 = 0, count1 = 0, counthalf = 0, circleClicked = 0, missedCircles = 0;
    int windowWidth = screenWidth+100, windowHeight = screenHeight+100;
    bool game = false, pauseGame = false, preGame = true, selectS = false, selectL = false, musicStart = false;;
    double runtime; 
    
    // Active circles array (for multiple circles)
    ActiveCircle activeCircles[MAX_ACTIVE_CIRCLES];
    for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
        activeCircles[i].active = false;
    }
    
    // Beatmap variables
    float circleSize = 60.0f;
    float outlineSize = circleSize * 5.0f;
    int totalCircles = 20; 
    char textAcc[32] = "   ";
    
    InitWindow(windowWidth, windowHeight, "Circles C Project");
    InitAudioDevice();
    
    // Load osu beatmap file
    //int mapChoice; char *difficulty;
    //beatmap details
    char beatmapPath[512], trackPath[512], bgPath[512], difficulty[100] = "HARD", mapChoice[100] = "Rockefeller Street";
    //SelectBeatmap(mapChoice, difficulty);
    sprintf(beatmapPath, "resources/%s/[%s].osu", mapChoice, difficulty);
    sprintf(trackPath, "resources/%s/track.mp3", mapChoice);
    sprintf(bgPath, "resources/%s/bg.png", mapChoice);
    Beatmap beatmap = LoadBeatmap(beatmapPath);
    Music backgroundMusic = LoadMusicStream(trackPath);
    Image image = LoadImage(bgPath);
    //beatmap = LoadBeatmap("resources/River Flows In You/[HARD].osu");
    // Music backgroundMusic = LoadMusicStream("resources/Absolute Zero/track.ogg");
    //Music backgroundMusic = LoadMusicStream("resources/River Flows In You/track.mp3");
    // Image image = LoadImage("resources/Absolute Zero/bg.png");
    Image image1 = LoadImage("resources/bgStart.png");
    circleSize = GetCircleRadius(beatmap.circleSize);
    outlineSize = circleSize * 1.5f;
    totalCircles = beatmap.hitObjectCount;
    printf("Beatmap mode enabled - %d circles\n", totalCircles);
    
    ImageResize(&image, windowWidth, windowHeight); ImageResize(&image1, windowWidth, windowHeight);
    Texture2D background = LoadTextureFromImage(image); Texture2D bgStart = LoadTextureFromImage(image1);
    UnloadImage(image); UnloadImage(image1);
    SetMusicVolume(backgroundMusic, 0.7f);
    
    SetTargetFPS(60);

    

    while(!WindowShouldClose()){
        runtime = GetTime();
        currentFps = GetFPS();
        UpdateMusicStream(backgroundMusic);
        
        BeginDrawing();

        
        if (preGame){
            // Menu screen
            // Draw background
            DrawTexture(bgStart, 0, 0, WHITE);
            DrawText(TextFormat("FPS = %d fps", currentFps), (float)windowWidth-150.0f, 10.0f, 20, WHITE);
            DrawText(TextFormat("runtime=%.2f s", runtime), (float)windowWidth-150.0f, 40.0f, 20, WHITE);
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
                    selectS = true, preGame = false;

                }
            }
        }
        else if (selectS == true){
            ClearBackground(BLACK);
            DrawCenteredText("SELECT SONG",(float)((screenHeight/2)-200.0f), 50, WHITE);
            int rcWidth = 120, rcHeight = 50;//could make functions in the future
            Vector2 fcPos = {
                200.0f, (float)((windowHeight-rcHeight)/2)};
            Vector2 fcSize = {rcWidth, rcHeight};
            Vector2 hcPos = {
                500.0f, (float)((windowHeight-rcHeight)/2)};
            Vector2 hcSize = {rcWidth, rcHeight};
            Vector2 rsPos = {
                800.0f, (float)((windowHeight-rcHeight)/2)};
            Vector2 rsSize = {rcWidth, rcHeight};
            DrawRectangleV(fcPos, fcSize, YELLOW);
            DrawText("F.C", 240.0f, (float)((windowHeight-rcHeight)/2+10), 30, BLACK);
            DrawRectangleV(hcPos, hcSize, YELLOW);
            DrawText("H.C", 540.0f, (float)((windowHeight-rcHeight)/2+10), 30, BLACK);
            DrawRectangleV(rsPos, rsSize, YELLOW);
            DrawText("R.S", 840.0f, (float)((windowHeight-rcHeight)/2+10), 30, BLACK);
        
            
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                Rectangle buttonRect = {
                    fcPos.x,
                    fcPos.y,
                    fcSize.x,
                    fcSize.y};

                if (CheckCollisionPointRec(mousePosition, buttonRect)){
                    snprintf(mapChoice, sizeof(mapChoice), "Facade");
                    //SelectBeatmap(mapChoice, difficulty);
                    // sprintf(beatmapPath, "resources/%s/[%s].osu", mapChoice, difficulty);
                    sprintf(trackPath, "resources/%s/track.mp3", mapChoice);
                    sprintf(bgPath, "resources/%s/bg.png", mapChoice);
                    //beatmap = LoadBeatmap(beatmapPath);
                    backgroundMusic = LoadMusicStream(trackPath);
                    Image image = LoadImage(bgPath);
                    ImageResize(&image, windowWidth, windowHeight); 
                    background = LoadTextureFromImage(image); 
                    UnloadImage(image);
                    // SetMusicVolume(backgroundMusic, 0.7f);
                    // PlayMusicStream(backgroundMusic);
                    // beatmap.playing = true;
                    // beatmap.startTime = GetTime();
                    selectL = true; selectS = false;
                    }
            }
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                Rectangle buttonRect = {
                    hcPos.x,
                    hcPos.y,
                    hcSize.x,
                    hcSize.y};

                if (CheckCollisionPointRec(mousePosition, buttonRect)){
                    snprintf(mapChoice, sizeof(mapChoice), "Harumachi Clover");
                    //SelectBeatmap(mapChoice, difficulty);
                    // sprintf(beatmapPath, "resources/%s/[%s].osu", mapChoice, difficulty);
                    sprintf(trackPath, "resources/%s/track.mp3", mapChoice);
                    sprintf(bgPath, "resources/%s/bg.png", mapChoice);
                    // beatmap = LoadBeatmap(beatmapPath);
                    backgroundMusic = LoadMusicStream(trackPath);
                    Image image = LoadImage(bgPath);
                    ImageResize(&image, windowWidth, windowHeight); 
                    background = LoadTextureFromImage(image); 
                    UnloadImage(image);
                    // SetMusicVolume(backgroundMusic, 0.7f);
                    // PlayMusicStream(backgroundMusic);
                    // beatmap.playing = true;
                    // beatmap.startTime = GetTime();
                    selectL = true; selectS = false;
                    }
            }
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                Rectangle buttonRect = {
                    rsPos.x,
                    rsPos.y,
                    rsSize.x,
                    rsSize.y};

                if (CheckCollisionPointRec(mousePosition, buttonRect)){
                    
                    snprintf(mapChoice, sizeof(mapChoice), "Rockefeller Street");
                    //SelectBeatmap(mapChoice, difficulty);
                    // sprintf(beatmapPath, "resources/%s/[%s].osu", mapChoice, difficulty);
                    sprintf(trackPath, "resources/%s/track.mp3", mapChoice);
                    sprintf(bgPath, "resources/%s/bg.png", mapChoice);
                    // beatmap = LoadBeatmap(beatmapPath);
                    backgroundMusic = LoadMusicStream(trackPath);
                    Image image = LoadImage(bgPath);
                    ImageResize(&image, windowWidth, windowHeight); 
                    background = LoadTextureFromImage(image); 
                    UnloadImage(image);
                    // SetMusicVolume(backgroundMusic, 0.7f);
                    // PlayMusicStream(backgroundMusic);
                    // beatmap.playing = true;
                    // beatmap.startTime = GetTime();
                    selectL = true; selectS = false;
                    }
            }
        }
        else if (selectL == true){
            ClearBackground(BLACK);
            DrawCenteredText("SELECT LEVEL",(float)((screenHeight/2)-200.0f), 50, WHITE);
            int rcWidth = 150, rcHeight = 50;//could make functions in the future
            Vector2 nPos = {//normal
                200.0f, (float)((windowHeight-rcHeight)/2)};
            Vector2 nSize = {rcWidth, rcHeight};
            Vector2 hPos = {//hard
                500.0f, (float)((windowHeight-rcHeight)/2)};
            Vector2 hSize = {rcWidth, rcHeight};
            Vector2 iPos = {//insane
                800.0f, (float)((windowHeight-rcHeight)/2)};
            Vector2 iSize = {rcWidth, rcHeight};
            DrawRectangleV(nPos, nSize, YELLOW);
            DrawText("NORMAL", 220.0f, (float)((windowHeight-rcHeight)/2+10), 30, BLACK);
            DrawRectangleV(hPos, hSize, YELLOW);
            DrawText("HARD", 535.0f, (float)((windowHeight-rcHeight)/2+10), 30, BLACK);
            DrawRectangleV(iPos, iSize, YELLOW);
            DrawText("INSANE", 820.0f, (float)((windowHeight-rcHeight)/2+10), 30, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                Rectangle buttonRect = {
                    nPos.x,
                    nPos.y,
                    nSize.x,
                    nSize.y};
                snprintf(difficulty, sizeof(difficulty), "NORMAL");

                if (CheckCollisionPointRec(mousePosition, buttonRect)){
                    sprintf(beatmapPath, "resources/%s/[%s].osu", mapChoice, difficulty);
                    beatmap = LoadBeatmap(beatmapPath);
                    // SetMusicVolume(backgroundMusic, 0.7f);
                    // PlayMusicStream(backgroundMusic);
                    beatmap.playing = true;
                    beatmap.startTime = GetTime();
                    game = true;selectL = false;
                }
            }
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                Rectangle buttonRect = {
                    hPos.x,
                    hPos.y,
                    hSize.x,
                    hSize.y};
                snprintf(difficulty, sizeof(difficulty), "HARD");

                if (CheckCollisionPointRec(mousePosition, buttonRect)){
                    sprintf(beatmapPath, "resources/%s/[%s].osu", mapChoice, difficulty);
                    beatmap = LoadBeatmap(beatmapPath);
                    // SetMusicVolume(backgroundMusic, 0.7f);
                    // PlayMusicStream(backgroundMusic);
                    beatmap.playing = true;
                    beatmap.startTime = GetTime();
                    game = true;selectL = false;
                }
            }
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                Rectangle buttonRect = {
                    iPos.x,
                    iPos.y,
                    iSize.x,
                    iSize.y};
                snprintf(difficulty, sizeof(difficulty), "INSANE");

                if (CheckCollisionPointRec(mousePosition, buttonRect)){
                    sprintf(beatmapPath, "resources/%s/[%s].osu", mapChoice, difficulty);
                    beatmap = LoadBeatmap(beatmapPath);
                    // SetMusicVolume(backgroundMusic, 0.7f);
                    // PlayMusicStream(backgroundMusic);
                    beatmap.playing = true;
                    beatmap.startTime = GetTime();
                    game = true;selectL = false;
                }
            }

        }
        else if (game == true && pauseGame == false) {
            float currentTime = (float)(GetTime() - beatmap.startTime);
            float currentTimeMs = currentTime * 1000.0f;
            ClearBackground(WHITE);
            DrawTexture(background, 0, 0, (Color){50,50,50,255});
            // if (IsKeyPressed(KEY_ESCAPE)){
            //     game = false;
            //     musicStart = false;
            //     StopMusicStream(backgroundMusic);
            //     // Reset 
            //     circleClicked = 0; count1 = 0; count2 = 0; count3 = 0; counthalf = 0; missedCircles = 0;
            //     score = 0;
            //     pauseGame = false;
            //     preGame = true;
            //     snprintf(textAcc, sizeof(textAcc), "   ");
                
            //     for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
            //         activeCircles[i].active = false;
            //     }
                
            //     for (int i = 0; i < beatmap.hitObjectCount; i++) {
            //         beatmap.hitObjects[i].spawned = false;
            //         beatmap.hitObjects[i].hit = false;
            //     }
            //     beatmap.currentIndex = 0;
            //     beatmap.playing = false;
            // }
            if (musicStart != true){
                SetMusicVolume(backgroundMusic, 0.7f);
                PlayMusicStream(backgroundMusic);
                musicStart = true;
            }
            for (int i = beatmap.currentIndex; i < beatmap.hitObjectCount; i++) {
                if (!beatmap.hitObjects[i].spawned && currentTimeMs >= beatmap.hitObjects[i].time) {
                    // empty slot in active circles
                    int slot = -1;
                    for (int j = 0; j < MAX_ACTIVE_CIRCLES; j++) {
                        if (!activeCircles[j].active) {
                            slot = j;
                            break;
                        }
                    }
                    
                    if (slot != -1) {
                        // spawn circle
                        beatmap.hitObjects[i].spawned = true;
                        activeCircles[slot].position = (Vector2){(float)beatmap.hitObjects[i].x+200, (float)beatmap.hitObjects[i].y+200};//padding from window
                        activeCircles[slot].outline = outlineSize;
                        activeCircles[slot].hitObjectIndex = i;
                        activeCircles[slot].active = true;
                        beatmap.currentIndex = i + 1;
                    } else {
                        printf("No active circle slot\n");
                        break;
                    }
                }
            }
            
            // update active circles (shrink outlines)
            for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                if (activeCircles[i].active) {
                    activeCircles[i].outline -= outlineSpd;
                    
                    // circle is missed (outline shrunk below circle size)
                    if (activeCircles[i].outline < circleSize) {
                        int objIndex = activeCircles[i].hitObjectIndex;
                        if (objIndex >= 0 && objIndex < beatmap.hitObjectCount) {
                            beatmap.hitObjects[objIndex].hit = true;
                            missedCircles++;
                            snprintf(textAcc, sizeof(textAcc), "MISS");
                            //DrawCenteredText(TextFormat("%s", textAcc), (float)((windowHeight/2)-200.0f), 50, WHITE);
                            printf("missed\n");
                            
                        }
                        activeCircles[i].active = false;
                        //circleClicked++;
                    }
                }
            }
            
            // draw circles n outline
            for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                if (activeCircles[i].active) {
                    DrawCircleV(activeCircles[i].position, circleSize, circleColor);

                    for (int t = 0; t < circleThickness; t++){
                        DrawCircleLinesV(activeCircles[i].position, activeCircles[i].outline + t, outlineColor);
                    }
                }

            }
            //flashes outline color for visibility
            // if (outlineColor.r == 255 && 
            //     outlineColor.g == 255 && 
            //     outlineColor.b == 0 && 
            //     outlineColor.a == 230){
                
            //         outlineColor = (Color){211,211,255,230};
            // }
            // else{
            //     outlineColor = (Color){255, 255, 0, 230};
            // }
            
            //check circle clicks
            //if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
            
            if (IsKeyPressed(KEY_Z)){
                Vector2 mousePosition = GetMousePosition();
                
                // checks circle hit on top
                
                for (int i = MAX_ACTIVE_CIRCLES - 1; i >= 0; i--) {
                    float accuracy;
                    
                    if (activeCircles[i].active) {
                        if (CheckCollisionPointCircle(mousePosition, activeCircles[i].position, circleSize)) {
                            //accuracy calc (higher score if user clicks when outline is closer to circle and on beat)
                            accuracy = (activeCircles[i].outline - circleSize) / (outlineSize - circleSize);
                            
                            if (accuracy <= 0.1f){
                                score += 300; count3++;
                                snprintf(textAcc, sizeof(textAcc), "300");
                                printf("300 perfect hit\n");
                            } 
                            else if (accuracy > 0.1 && accuracy <= 0.2f) {
                                score += 200;count2++;
                                snprintf(textAcc, sizeof(textAcc), "200");
                                printf("200 great hit\n");
                            }
                            else if (accuracy > 0.2 && accuracy <= 0.4f) {
                                score += 100;count1++;
                                snprintf(textAcc, sizeof(textAcc), "100");
                                printf("100 good hit\n");
                            }
                            else {
                                score += 50;counthalf++;
                                snprintf(textAcc, sizeof(textAcc), "50");
                                printf("50 hit\n");
                            }
                        
                            // mark if hit
                            int objIndex = activeCircles[i].hitObjectIndex;
                            if (objIndex >= 0 && objIndex < beatmap.hitObjectCount) {
                                beatmap.hitObjects[objIndex].hit = true;
                            }
                            activeCircles[i].active = false;
                            circleClicked++;
                            // snprintf(textAcc, );
                            // const char *textAcc = TextFormat("%0.f", accuracy);
                            //DrawTextV(TextFormat("%s",textAcc), activeCircles[i].position);
                            //DrawCenteredText(TextFormat("%s",textAcc), (float)((windowHeight/2)-200.0f), 50, WHITE);
                            break; // one circle per click/hit
                        }
                    }
                }
            }
            
            // beatmap completion check
            bool allHit = true;
            for (int i = 0; i < beatmap.hitObjectCount; i++) {
                if (beatmap.hitObjects[i].spawned && !beatmap.hitObjects[i].hit) {
                    allHit = false;
                    break;
                }
            }
            
            if (allHit && beatmap.currentIndex >= beatmap.hitObjectCount) {
                pauseGame = true;
                game = false;
                musicStart = false;

                StopMusicStream(backgroundMusic);
            }

            
            // Draw UI
            DrawText(TextFormat("Score: %d", score), 10, 10, 20, WHITE);
            DrawText(TextFormat("Circles: %d/%d", circleClicked, beatmap.hitObjectCount), 10, 40, 20, WHITE);
            DrawText(TextFormat("Missed: %d", missedCircles), 10, 70, 20, WHITE);
            //DrawText(TextFormat("Time: %.1fs", currentTime), 10, 100, 16, WHITE);
            DrawText(TextFormat("FPS = %d fps", currentFps), (float)windowWidth-150.0f, 10.0f, 20, WHITE);
            DrawText(TextFormat("runtime=%.2f s", runtime), (float)windowWidth-150.0f, 40.0f, 20, WHITE);
            DrawCenteredText(textAcc, (float)((windowHeight/2)-200.0f), 50, GOLD);
            // Progress bar
            float progress = (float)circleClicked / beatmap.hitObjectCount;
            DrawRectangle(0, windowHeight - 10, windowWidth, 5, DARKGRAY);
            DrawRectangle(0, windowHeight - 10, (int)(windowWidth * progress), 5, GREEN);
        }
        // fail screen 
        if(pauseGame){
            int requiredPass = beatmap.hitObjectCount/2;
            
            if(circleClicked > requiredPass){
                ClearBackground(BLACK);
                DrawCenteredText("PASSED", 100.0f, 50, WHITE);
                DrawCenteredText("WELL PLAYED!", 220, 30, GREEN);
            }
            else{
                ClearBackground(BLACK);
                DrawCenteredText("FAILED", 100.0f, 50, WHITE);
                DrawCenteredText("PRESS Z TO CLICK CIRCLES", 220, 50, RED);
            }
            
            //DrawText(TextFormat("Circles clicked = %d/%d", circleClicked, beatmap.hitObjectCount), 10, 0, 20, WHITE);
            DrawText(TextFormat("SCORE = %d", score), 10, 10, 20, WHITE);
            DrawText(TextFormat("300 = %d", count3), 10, 40, 20, BLUE);
            DrawText(TextFormat("200 = %d", count2), 10, 70, 20, GREEN);
            DrawText(TextFormat("100 = %d", count1), 10, 100, 20, YELLOW);
            DrawText(TextFormat("50 = %d", counthalf), 10, 130, 20, ORANGE);
            DrawText(TextFormat("MISS = %d", missedCircles), 10, 160, 20, RED);
            
            
            int rectangleWidth = 220, rectangleHeight = 100;
            Vector2 rectanglePosition = {
                (float)((windowWidth-rectangleWidth)/2), 300.0f};
            Vector2 rectangleSize = {rectangleWidth, rectangleHeight};
            DrawRectangleV(rectanglePosition, rectangleSize, YELLOW);
            DrawCenteredText("CONTINUE", 340.0f, 35, BLACK);
            
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePosition = GetMousePosition();
                Rectangle buttonRect = {
                    rectanglePosition.x,
                    rectanglePosition.y,
                    rectangleSize.x,
                    rectangleSize.y};
                    
                if (CheckCollisionPointRec(mousePosition, buttonRect)){
                    // Reset 
                    circleClicked = 0; count1 = 0; count2 = 0; count3 = 0; counthalf = 0; missedCircles = 0;
                    score = 0;
                    pauseGame = false;
                    preGame = true;
                    snprintf(textAcc, sizeof(textAcc), "   ");
                    
                    for (int i = 0; i < MAX_ACTIVE_CIRCLES; i++) {
                        activeCircles[i].active = false;
                    }
                    
                    for (int i = 0; i < beatmap.hitObjectCount; i++) {
                        beatmap.hitObjects[i].spawned = false;
                        beatmap.hitObjects[i].hit = false;
                    }
                    beatmap.currentIndex = 0;
                    beatmap.playing = false;
                }
            }
        }
        
        EndDrawing();
    }
    
    UnloadTexture(background);
    UnloadMusicStream(backgroundMusic);
    UnloadBeatmap(&beatmap);
    CloseAudioDevice();
    CloseWindow();
    
    return 0;
}