#include <raylib.h>
#include <raymath.h>
#include <iostream>
#include <sstream>
#include "car.h"
#include "trackData.h"
#include "block.h"
#include "menu.h"
#include "skidmark.h"

using namespace std;

menu MainMenu, TrackSelectMenu, TrackEditMenu;
menu currentMenu, menuQueue[10];
unsigned short int currentMenuQID = 0;//holds the currentMenu queueID

state currentState = state::MENU;

Model blockModels[10];

Texture2D skids;

unsigned char trackGrid[200][20][200] = { 0 };//the grid for the track using 1 byte per grid(goes from 0-255, 255 diferent blocks with 0 as empty) 
int gridLookup[200][20][200] = { -1 };//to quickly access the blocks in trackData.blocks


//for the rpm indicator, positions and rotation
float circleAngle = 90;

Vector2 rec1P = Vector2{ 20, 113 }, rec1P2 = Vector2{ 20, 113 };
Vector2 rec2P = Vector2{ 335, 62 }, rec2P2 = Vector2{ 335, 62 };
Vector2 qcircP = Vector2{ 335, 111 };
Vector2 ind = Vector2{ 1450, 820 };
//the colors
Color rec1c1 = BLACK, rec1c2 = BLACK, rec2c1 = BLACK, rec2c2 = BLACK, qcircc = BLACK;
//the display rpm
float displayRpm = 1000;
//rpm indicator scale
float scale = 0.4f;
//rpm indicator textures
Texture2D quarterCircle, indicator, rec1, rec2;
Texture2D outline, inlineT;
//fonts
Font russo, jadrien;

void updateRpmInd(int gear)
{
    //calculate the colors and positions of the lines depending on rpm and gear
    if (displayRpm <= 1750)
    {
        rec1c1 = GREEN;
        if (displayRpm < 1250)
            rec1c1 = YELLOW;
        rec1c2 = BLACK;
        rec2c1 = BLACK;
        rec2c2 = BLACK;
        qcircc = BLACK;
        rec1P2 = rec1P + Vector2{ ((displayRpm - 500) / 1250) * rec1.width * scale, 0.0f };

    }
    if (displayRpm >= 1750 && displayRpm <= 3000)
    {
        rec1c1 = GREEN;
        rec1c2 = GREEN;
        if ((displayRpm > 2900 && gear == 7))
        {
            rec1c1 = RED;
            rec1c2 = RED;
        }
        rec2c1 = BLACK;
        rec2c2 = BLACK;
        qcircc = BLACK;
        rec1P2 = rec1P + Vector2{ ((displayRpm - 1750) / 1250) * rec1.width * scale, 0.0f };
    }
    if (displayRpm >= 3000 && displayRpm <= 3500)
    {
        rec1c1 = GREEN;
        rec1c2 = GREEN;
        rec2c1 = BLACK;
        rec2c2 = BLACK;
        qcircc = GREEN;
        circleAngle = ((3500 - displayRpm) / 500) * 90;
        rec1P2 = rec1P + Vector2{ rec1.width * scale, 0.0f };
    }
    if (displayRpm >= 3500 && displayRpm <= 4250)
    {
        rec1c1 = GREEN;
        rec1c2 = GREEN;
        rec2c1 = GREEN;
        rec2c2 = BLACK;
        qcircc = GREEN;
        if (displayRpm > 3850)
        {
            rec1c1 = RED;
            rec1c2 = RED;
            rec2c1 = RED;
            rec2c2 = BLACK;
            qcircc = RED;
        }
        rec2P2 = rec2P - Vector2{ 0.0f, ((displayRpm - 3500) / 750) * rec2.height * scale };
        rec1P2 = rec1P + Vector2{ rec1.width * scale, 0.0f };
        circleAngle = 0.0f;

    }
    if (displayRpm >= 4250)
    {
        rec1c1 = RED;
        rec1c2 = RED;
        rec2c1 = RED;
        rec2c2 = RED;
        qcircc = RED;
        rec2P2 = rec2P - Vector2{ 0.0f, ((displayRpm - 4250) / 750) * rec2.height * scale };
        rec1P2 = rec1P + Vector2{ rec1.width * scale, 0.0f };
        circleAngle = 0.0f;
    }
}

void drawRpmDisplay()
{
    //draw the rpm indicator
    DrawTextureEx(inlineT, ind, 0.0f, scale, WHITE);
    DrawTextureEx(quarterCircle, qcircP + ind, circleAngle, scale, qcircc);
    DrawTextureEx(rec1, rec1P + ind, 0.0f, scale, rec1c1);
    DrawTextureEx(rec1, rec1P2 + ind, 0.0f, scale, rec1c2);
    DrawTextureEx(rec2, rec2P + ind, 0.0f, scale, rec2c1);
    DrawTextureEx(rec2, rec2P2 + ind, 0.0f, scale, rec2c2);
    DrawTextureEx(outline, ind, 0.0f, scale, rec1c1);
    DrawTextureEx(indicator, ind, 0.0f, scale, WHITE);
}

void drawSpeedGear(car aCar)
{
    stringstream gear;
    gear << aCar.gear;//make the gear a string

    //draw the gear in the correct position depending on its value
    if (aCar.gear == 0)
    {
        DrawTextEx(russo, "R", Vector2{ 304, 34 } + ind, 60, 1, rec1c1);
    }
    else if (aCar.gear == 1)
    {
        DrawTextEx(russo, gear.str().c_str(), Vector2{ 311, 34 } + ind, 60, 1, rec1c1);
    }
    else if (aCar.gear == 4)
    {
        DrawTextEx(russo, gear.str().c_str(), Vector2{ 304, 34 } + ind, 60, 1, rec1c1);
    }
    else if (aCar.gear == 6)
    {
        DrawTextEx(russo, gear.str().c_str(), Vector2{ 306, 34 } + ind, 60, 1, rec1c1);
    }
    else
    {
        DrawTextEx(russo, gear.str().c_str(), Vector2{ 308, 34 } + ind, 60, 1, rec1c1);
    }

    int drawSpeed = int(abs(aCar.displaySpeed));//make the speed an integer

    stringstream sp;

    //put the correct number of 0's in front of the speed
    if (drawSpeed < 10)
    {
        sp << "00" << drawSpeed;
    }
    else if (drawSpeed < 100)
    {
        sp << "0" << drawSpeed;
    }
    else
    {
        sp << drawSpeed;
    }

    //draw the speed
    if (drawSpeed < 1000)
        DrawTextEx(jadrien, sp.str().c_str(), Vector2{ 73, 12 } + ind, 110, 1, WHITE);
    else
        DrawTextEx(jadrien, sp.str().c_str(), Vector2{ 73, 12 } + ind - Vector2{ 49, 0 }, 110, 1, WHITE);
}

void drawScreen(Camera3D camera, car aCar, trackData track, block temp, int blockId, SkidmarkRenderer& skidmarkRenderer)
{
    stringstream deb;

    BeginDrawing();
    ClearBackground(SKYBLUE);
    BeginMode3D(camera);


    Matrix carRotation = {
        aCar.forward.x, aCar.up.x,    aCar.right.x,  0,
        aCar.forward.y, aCar.up.y,    aCar.right.y,  0,
        aCar.forward.z, aCar.up.z,    aCar.right.z,  0,
        0,              0,            0,              1
    };

    aCar.model.transform = carRotation;

    for(auto s : aCar.collisionSpheres)
    {
        if(s.touching)
            DrawSphere(s.center, s.radius, s.blockIdCol > 1 ? RED : GREEN);
        else
            DrawSphere(s.center, s.radius, s.blockIdCol > 1 ? Color{100, 0, 0, 255} : DARKGREEN);
    }
    
    DrawModel(aCar.model, aCar.position, 1.0f, WHITE);

    if(currentState == state::TRACK_EDIT)
    {
        DrawModelEx(blockModels[temp.blockID], Vector3Add(temp.position, Vector3{ 0.0f, 0.2f, 0.0f }), Vector3{0, 1, 0}, (float)temp.rotation, Vector3{1.0f, 1.0f, 1.0f}, Color{130, 130, 130, 100});
    }

    for (auto b : track.blocks)
    {
        if (b.placed)
            if (b.blockID > 1)
                DrawModelEx(blockModels[b.blockID], b.position, Vector3{ 0, 1, 0 }, (float)b.rotation, Vector3{ 1, 1, 1 }, DARKGRAY);
            else
                DrawModelEx(blockModels[b.blockID], b.position, Vector3{ 0, 1, 0 }, (float)b.rotation, Vector3{ 1, 1, 1 }, DARKGRAY);
    }

    skidmarkRenderer.Draw();

    EndMode3D();

    deb << "Angle: " << aCar.angle.x << " " << aCar.angle.y << " " << aCar.angle.z;
    deb << "\noldAngle: " << aCar.oldAngle.x << " " << aCar.oldAngle.y << " " << aCar.oldAngle.z;
    deb << "\nAngleMovement: " << aCar.angleMovement.x << " " << aCar.angleMovement.y << " " << aCar.angleMovement.z;
    deb << "\nposition: " << aCar.position.x << " " << aCar.position.y << " " << aCar.position.z;
    deb << "\nUp: " << aCar.up.x << ' ' << aCar.up.y << ' ' << aCar.up.z;
    deb << "\nright: " << aCar.right.x << ' ' << aCar.right.y << ' ' << aCar.right.z;
    deb << "\nforward: " << aCar.forward.x << ' ' << aCar.forward.y << ' ' << aCar.forward.z;
    deb << "\nlateralSpeed: " << aCar.lateralSpeed;
    deb << "\nturnAmount: " << aCar.trnAmnt;
    deb << "\nsteerValue: " << aCar.actionArray[int(actions::STEER)];
    deb << "\n\nSpeed: " << aCar.speed;
    deb << "\ndisplaySpeed: " << aCar.displaySpeed;
    deb << "\ngear: " << aCar.gear;
    deb << "\nrpm: " << aCar.rpm;
    deb << "\nslidingDecel: " << aCar.slidingDecel;
    deb << "\nfalling: " << aCar.falling;
    deb << "\nfallFramesCounter: " << aCar.fallFramesCounter;
    deb << "\npushDists: " << aCar.collisionSpheres[0].pushDist << " " << aCar.collisionSpheres[1].pushDist << " " << aCar.collisionSpheres[2].pushDist << " " << aCar.collisionSpheres[3].pushDist;
    deb << "\n\nblocksSize: " << track.blocks.size();
    deb << "\nblockID: " << blockId;

    DrawText(deb.str().c_str(), 50, 100, 25, DARKGREEN);
    DrawFPS(50, 50);

    float targetRpm = 0.0f;

    if (aCar.gear > 0)
        targetRpm = aCar.rpm + 1000;//make target rpm be 1000 bigger than the car rpm
    else if(aCar.gear == 0)
        targetRpm = abs(aCar.rpm) + 1000;//make target rpm be positive in reverse

    if (targetRpm < 500)//make target rpm be in 500-5000 range
        targetRpm = 500;
    if (targetRpm > 5000)
        targetRpm = 5000;

    displayRpm += (targetRpm - displayRpm) * 0.1f;//make displayRpm follow target rpm smoothly

    updateRpmInd(aCar.gear);//update rpm indicator colors and line lengths

    drawRpmDisplay();//draw all of the rpm indicator

    drawSpeedGear(aCar);//draw the speed ang gear on the rpm display

    EndDrawing();
}

void loadMenus()
{
    MainMenu.background = LoadTexture("M_menu_placeholder.png");

    button temp;

    temp.position = Vector2{ 200, 200 };
    temp.topLeftCorner = temp.position;
    temp.bottomRightCorner = temp.position + Vector2{ 300, 100 };
    temp.buttonTexture = LoadTexture("play_placeholder.png");
    temp.action = "openMenu";
    temp.menuToOpen = &TrackSelectMenu;
    temp.trackName = "01.trk";

    MainMenu.menuButtons.push_back(temp);

    temp.position = Vector2{ 200, 400 };
    temp.topLeftCorner = temp.position;
    temp.bottomRightCorner = temp.position + Vector2{ 300, 100 };
    temp.buttonTexture = LoadTexture("edit_placeholder.png");
    temp.action = "openMenu";
    temp.menuToOpen = &TrackEditMenu;
    temp.trackName = "01.trk";

    MainMenu.menuButtons.push_back(temp);

    TrackSelectMenu.background = LoadTexture("T_S_M_placeholdet.png");

    temp.position = Vector2{ 200, 200 };
    temp.topLeftCorner = temp.position;
    temp.bottomRightCorner = temp.position + Vector2{ 300, 100 };
    temp.buttonTexture = LoadTexture("Trk_01_placeholder.png");
    temp.action = "playTrack";
    temp.menuToOpen = nullptr;
    temp.trackName = "01.trk";

    TrackSelectMenu.menuButtons.push_back(temp);

    TrackEditMenu.background = LoadTexture("M_menu_placeholder.png");

    temp.position = Vector2{ 200, 200 };
    temp.topLeftCorner = temp.position;
    temp.bottomRightCorner = temp.position + Vector2{ 300, 100 };
    temp.buttonTexture = LoadTexture("Trk_01_placeholder.png");
    temp.action = "editTrack";
    temp.menuToOpen = nullptr;
    temp.trackName = "01.trk";

    TrackEditMenu.menuButtons.push_back(temp);

}

int main()
{
    InitWindow(100, 100, "TrackGame");

    int monitor = GetCurrentMonitor();
    int height = GetMonitorHeight(monitor);
    int width = GetMonitorWidth(monitor);
    int vsync = GetMonitorRefreshRate(monitor);

    SetWindowSize(width, height);
    //SetTargetFPS(vsync);
    SetTargetFPS(100);
    //SetTargetFPS(5);
    SetWindowPosition(0, 0);
    ToggleFullscreen();

    SetExitKey(KEY_GRAVE);

    Camera3D camera;
    camera.position = Vector3{ 10, 10, 10 };
    camera.target = Vector3{ 0, 0, 0 };
    camera.up = Vector3{ 0, 1, 0 };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    cout << monitor << '\n' << height << '\n' << width << '\n' << vsync;
    //block size 10 units
    car aCar;

    blockModels[0] = LoadModel("roadBlock.glb");
    blockModels[1] = LoadModel("roadBlockS.glb");
    blockModels[2] = LoadModel("roadBlockSmallStoH.glb");
    blockModels[3] = LoadModel("roadBlockHill.glb");
    blockModels[4] = LoadModel("roadBlockSmallHtoS.glb");

    skids = LoadTexture("test_skidmarks.png");
    SkidmarkRenderer skidmarkRenderer;
    skidmarkRenderer.Init(skids);

    aCar.model = LoadModel("carModelB.glb");

    russo = LoadFont("RussoOne-Regular.ttf");
    jadrien = LoadFont("JadrienDemo-vVZy.ttf");

    quarterCircle = LoadTexture("quarterCircle.png"), indicator = LoadTexture("rpm indicator.png"), rec1 = LoadTexture("rectangle1.png"), rec2 = LoadTexture("rectangle2.png");
    outline = LoadTexture("rpm indicator outline.png"), inlineT = LoadTexture("rpm indicator inline.png");

    loadMenus();

    currentMenu = MainMenu;
    menuQueue[0] = MainMenu;
    currentMenuQID = 0;

    std::string trackName = "01.trk";

    trackData track;
    // track.readTrackFile(trackName, blockModels);

    int blockId = 1;

    block temp(Vector3{ 0, 0 , 0 }, 0, blockId, blockModels[blockId]);
    int rotation = 0;

    while (!WindowShouldClose())
    {

        aCar.updateInputs();

        if (IsKeyPressed(KEY_V))
            SetTargetFPS(5);
        if (IsKeyPressed(KEY_B))
            SetTargetFPS(100);

        if (IsKeyPressed(KEY_F11))
        {
            ToggleFullscreen();
        }
        
        if (currentState == state::MENU)
        {
            std::string act, trkName;
            menu toOpn;

            BeginDrawing();
            
            currentMenu.drawMenu();
            
            EndDrawing();

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                if (currentMenu.updateButtonHit(GetMousePosition(), act, toOpn, trkName))
                {
                    std::cout << "1\n";

                    if (act == "openMenu")
                    {
                        currentMenuQID++;
                        currentMenu = toOpn;
                        menuQueue[currentMenuQID] = currentMenu;
                    }
                    else if (act == "playTrack")
                    {
                        currentState = state::TRACK;
                        track.readTrackFile(trkName, blockModels, trackGrid, gridLookup);
                    }
                    else if (act == "editTrack")
                    {
                        currentState = state::TRACK_EDIT;
                        track.readTrackFile(trkName, blockModels, trackGrid, gridLookup);
                        trackName = trkName;
                    }
                }
            }
            if (aCar.actionArray[int(actions::MENU)])
            {
                if (currentMenuQID > 0)
                    currentMenu = menuQueue[--currentMenuQID];
            }
        }

        if(currentState == state::TRACK_EDIT)
        {
            if (aCar.actionArray[int(actions::MENU)])
            {
                currentState = state::MENU;
                currentMenu = menuQueue[currentMenuQID];
                track.saveTrackFile(trackName, trackGrid, gridLookup);
            }

            if (IsKeyPressed(KEY_M))
                blockId++;
            if (IsKeyPressed(KEY_N))
                blockId--;
            temp.blockID = blockId;
            temp.blockModel = blockModels[blockId];

            int xMove = 10 * (IsKeyPressed(KEY_W) - IsKeyPressed(KEY_S));
            float yMove = 2.5 * (IsKeyPressed(KEY_R) - IsKeyPressed(KEY_F));
            int zMove = 10 * (IsKeyPressed(KEY_D) - IsKeyPressed(KEY_A));

            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
            {
                rotation += 90;
                if (rotation == 360)
                    rotation = 0;
            }

            temp.position.x += xMove;
            temp.position.y += yMove;
            temp.position.z += zMove;
            temp.rotation = rotation;

            if (temp.position.x < 0)
                temp.position.x = 0;
            if (temp.position.y < 0)
                temp.position.y = 0;
            if (temp.position.z < 0)
                temp.position.z = 0;

            if (IsKeyPressed(KEY_ENTER))
            {  
                track.blocks.push_back(temp);
                gridLookup[int(temp.position.x / 10)][int(temp.position.y / 2.5)][int(temp.position.z / 10)] = track.blocks.size() - 1;
                trackGrid[int(temp.position.x / 10)][int(temp.position.y / 2.5)][int(temp.position.z / 10)] = temp.blockID;
            }
            else if (IsKeyPressed(KEY_DELETE))
            {
                if (trackGrid[int(temp.position.x / 10)][int(temp.position.y / 2.5)][int(temp.position.z / 10)] != 0)
                {
                    track.blocks[gridLookup[int(temp.position.x / 10)][int(temp.position.y / 2.5)][int(temp.position.z / 10)]].placed = false;
                    trackGrid[int(temp.position.x / 10)][int(temp.position.y / 2.5)][int(temp.position.z / 10)] = 0;
                    gridLookup[int(temp.position.x / 10)][int(temp.position.y / 2.5)][int(temp.position.z / 10)] = -1;
                }
            }

            aCar.updatePhysics(camera, track, currentState, skidmarkRenderer);
            drawScreen(camera, aCar, track, temp, blockId, skidmarkRenderer);
        }

        if(currentState == state::TRACK)
        {
            if (aCar.actionArray[int(actions::MENU)])
            {
                currentState = state::MENU;
                currentMenu = menuQueue[currentMenuQID];
            }

            aCar.updatePhysics(camera, track, currentState, skidmarkRenderer);
            drawScreen(camera, aCar, track, temp, blockId, skidmarkRenderer);
        }

    }

    skidmarkRenderer.Unload();
    UnloadTexture(skids);

}

