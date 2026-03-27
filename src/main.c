#include "raylib.h"
#include "stdio.h"

// TO RUN AND BUILD, make, .\game.exe
void DrawCenteredText(const char *text, int yPos, int fontSize, Color color){
    int textWidth = MeasureText(text, fontSize);
    int xPos = (GetScreenWidth()-textWidth)/2;
    DrawText(text,xPos, yPos, fontSize, color);
}
int main(void){
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    const int screenWidth = 960, screenHeight = 540, setBall = 3;//1920x1080 ratio
    const float ballSize = 60.0f, outlineSize = ballSize*1.5, outlineSpd = 0.75f;
    //const float ballSize = 45.0f, outlineSize = ballSize*1.5, outlineSpd = 0.50f;
    const Color outlineColor = {255, 215, 0, 200}, ballColor = {255, 255, 0, 230};
    int ballCount = 0, ballThickness = 3, currentFps, score = 0, ballclicked = 0, windowWidth = screenWidth+100, windowHeight = screenHeight+100;
    float ballOutline = outlineSize;
    bool pauseGame = false, pauseTimeSet = false, gameStart = false, PreGame = true;
    double runtime, pauseTime = 0, usertime, starttime = 0;
    Vector2 ballPosition = {(float)screenWidth/2, (float)screenHeight/2};
    
    InitWindow(windowWidth, windowHeight, "OSU DEMO");
    InitAudioDevice();
    //Image image = LoadImage("resources/2165225 natori - Absolute Zero (TV Size)/95858789_p6.jpg");
    Image image = LoadImage("resources/2165225 natori - Absolute Zero (TV Size)/95858789.png");

    ImageResize(&image, windowWidth, windowHeight);//bgimg resize
    Texture2D background = LoadTextureFromImage(image);
    //HideCursor();//to create a new skin for cursor visibility
    SetTargetFPS(60);
    Music backgroundMusic = LoadMusicStream("resources/2165225 natori - Absolute Zero (TV Size)/op.ogg");

    while(!WindowShouldClose()){
        runtime = GetTime();
        currentFps = GetFPS();
        UpdateMusicStream(backgroundMusic);
        BeginDrawing();

            //action on ball click
            //draw circle and outline
            ClearBackground(WHITE);
            DrawTexture(background, 0, 0, (Color){50,50,50,255});
            DrawText(TextFormat("FPS = %d fps", currentFps), (float)screenWidth-120.0f, 10.0f, 20, WHITE);
            DrawText(TextFormat("runtime=%.2f s", runtime), (float)screenWidth-120.0f, 30.0f, 20, WHITE);
            DrawText(TextFormat("Pause time = %.2f s", pauseTime), (float)screenWidth-120.0f, 50.0f, 20, WHITE);
            
            
            //if (runtime > 1.0){
            if (PreGame){
                //DrawTexture(background, 0, 0, WHITE);
                DrawCenteredText("CLICK CIRCLES",(float)((screenHeight/2)-200.0f), 50, WHITE);
                //DrawText(TextFormat("CLICK CIRCLES"), (float)screenWidth/2, (float)((screenHeight/2)-200.0f), 50, BLACK);
                // Vector2 rectanglePosition = {(float)windowWidth/2, 300.0f}, rectangleSize = {120, 100};
                // DrawRectangleV(rectanglePosition, rectangleSize, BLUE);
                // DrawText("PLAY", (float)windowWidth/2 + 15.0f, 350.0f, 30, BLACK);
                int rectangleWidth = 120, rectangleHeight = 50;
                Vector2 rectanglePosition = {
                    (float)((windowWidth-rectangleWidth)/2), 300.0f}, 
                    rectangleSize = {rectangleWidth, rectangleHeight};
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


                        PreGame = !PreGame;
                    }
                }
            }
            else {

                if (!gameStart && !pauseGame){
                    starttime = GetTime();
                    PlayMusicStream(backgroundMusic);
                    gameStart = true;

                }
                
                if(ballOutline < ballSize){                
                    if (ballCount != setBall){
                        ballCount += 1;
                        ballOutline = outlineSize;
                        ballPosition = (Vector2){
                            (float)GetRandomValue(outlineSize, screenWidth - outlineSize), 
                            (float)GetRandomValue(outlineSize, screenHeight - outlineSize)};
                        
                    }
                    else{
                        ballCount += 1;
                        //pauseGame = true;
                    }
                }         
                if (ballCount == setBall && pauseTimeSet == false){
                    pauseGame = true, pauseTimeSet = true;
                    pauseTime = GetTime();
                }

                if (!pauseGame){
                    ClearBackground(WHITE);
                    

                    // char textPlaceholder[100];
                    // sprintf(textPlaceholder, "ballcount=%d\n", ballCount);
                    // DrawCenteredText(textPlaceholder, 100.0f, 20, BLACK);
                    //DrawText(TextFormat("ballcount=%d\n", ballCount), (float)screenWidth/2, 100.0f , 20, BLACK);
                    //DrawText(TextFormat("ballclicked=%d\n", ballclicked), (float)screenWidth/2, 50.0f , 20, BLACK);
                    DrawCircleV(ballPosition, ballSize, ballColor);
                    for (int i = 0; i < ballThickness; i++){
                        DrawCircleLinesV(ballPosition, ballOutline + i, outlineColor);
                    }
                    
                    //DrawCircleLinesV(ballPosition, ballOutline+1, outlineColor);
                    //DrawCircleLinesV(ballPosition, ballOutline+2, outlineColor);
                    ballOutline -= outlineSpd;
                }
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                    Vector2 mousePosition = GetMousePosition();
                    if (CheckCollisionPointCircle(mousePosition, ballPosition, ballSize)){
                        if (setBall != ballCount){
                            if (((ballOutline-ballSize)/(outlineSize-ballSize))<= 0.2){
                                score += 300;
                            }
                            if (((ballOutline-ballSize)/(outlineSize-ballSize))> 0.2){
                                score += 50;
                            } 
                            ballOutline = outlineSize;
                            ballclicked += 1;
                            ballCount += 1;
                            ballPosition = (Vector2){(float)GetRandomValue(outlineSize, screenWidth - outlineSize), (float)GetRandomValue(outlineSize, screenHeight - outlineSize)};

                        }
                        else{
                            ballCount += 1;
                            //pauseGame = true;
                        }
                    }
                }  


                
                //ball click check

                //action if game is done
                //if(pauseGame){

                
                if(pauseGame && (runtime - pauseTime > 0.05)){
                    usertime = pauseTime - starttime;
                    StopMusicStream(backgroundMusic);
                    if(ballclicked >= setBall/2){
                        ClearBackground(GREEN);
                        DrawCenteredText("ROUND PASSED", 100.0f, 50, WHITE);
                        //DrawText("ROUND PASSED", (float)windowWidth/2, 100.0f , 50, BLACK);
                    }
                    else{
                        ClearBackground(RED);
                        DrawCenteredText("ROUND FAILED", 100.0f, 50, WHITE);
                        //DrawText("ROUND FAILED", (float)windowWidth/2, 100.0f , 50, BLACK);
                    }
                    //DrawLine(windowWidth/2, 0, windowWidth/2, windowHeight, BLACK);
                    DrawText(TextFormat("balls clicked = %d/%d", ballclicked, setBall), 5.0f,0, 20, WHITE); 
                    DrawText(TextFormat("SCORE = %d", score), 5.0f,40, 20, WHITE); 
                    DrawText(TextFormat("Time Record = %.1f s", (float)usertime), 5.0f, 20, 20, WHITE); 
                    //DrawText("CONTINUE", (float)windowWidth/2, 150.0f , 50, BLACK); 
                    int rectangleWidth = 220, rectangleHeight = 50;
                    Vector2 rectanglePosition = {(float)((windowWidth-rectangleWidth)/2), 300.0f};
                    Vector2 rectangleSize = {rectangleWidth, rectangleHeight};
                    Vector2 rectanglePosition2 = {(float)((windowWidth-rectangleWidth)/2), 400.0f};
                    
                    DrawRectangleV(rectanglePosition, rectangleSize, YELLOW);
                    DrawRectangleV(rectanglePosition2, rectangleSize, YELLOW);
                    DrawCenteredText("RETRY", 310.0f, 30, BLACK);
                    DrawCenteredText("QUIT", 410.0f, 30, BLACK);
                    //DrawText("CONTINUE", (float)windowWidth/2 + 15.0f, 350.0f, 30, BLACK); 


                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                        Vector2 mousePosition = GetMousePosition();
                        Rectangle buttonRect = {
                            rectanglePosition.x,
                            rectanglePosition.y,
                            rectangleSize.x,
                            rectangleSize.y};

                        if (CheckCollisionPointRec(mousePosition, buttonRect)){
                            ballPosition = (Vector2){
                                (float)GetRandomValue(outlineSize, screenWidth - outlineSize), 
                                (float)GetRandomValue(outlineSize, screenHeight - outlineSize)};
                            ballclicked = 0, ballCount = 0, starttime = 0, score = 0;
                            ballOutline = outlineSize;
                            pauseGame = false, pauseTimeSet = false, gameStart = false;
                        }
                    }
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                        Vector2 mousePosition = GetMousePosition();
                        Rectangle buttonRect = {
                            rectanglePosition2.x,
                            rectanglePosition2.y,
                            rectangleSize.x,
                            rectangleSize.y};

                        if (CheckCollisionPointRec(mousePosition, buttonRect)){
                            CloseWindow();
                        }
                    }
                }
            }
        EndDrawing();
    }
    UnloadTexture(background);
    UnloadMusicStream(backgroundMusic);
    CloseAudioDevice();

    CloseWindow();
    return 0;
}