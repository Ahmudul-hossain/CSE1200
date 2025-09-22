#include "iGraphics.h"
#include "math.h"
#include "Yellow_Unit.hpp"
#include "Archer.hpp"
#include "Fire.hpp"
#include "Boss.hpp"

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720
#define MAP_1_FRAMES 8
#define MAP_2_FRAMES 8

#define EXIT_BTN_X 1150
#define EXIT_BTN_Y 650
#define EXIT_BTN_W 100
#define EXIT_BTN_H 40

// ================= Global Variables ==================
bool confirmExit = false;
int menu = 1;
bool hoverStart = false, hoverInstructions = false, hoverExit = false;
bool isGameOver = false;
int currentMap = 1;
bool Music_On = true;
// Timers for levels
int level1_Timer = 30;
int level2_Timer = 60; // Level 2 has more time
bool timeOver = false;

// Transition from level 1 to 2
bool levelTransition = false;
int transitionTimer = 0;
char transitionText[100];
int Transition_BG;

// Map Frames
int Map_1_Frames[MAP_1_FRAMES];
int Map_2_Frames[MAP_2_FRAMES];
int Image_Index = 0, Direction = 1;
int Frame_Delay = 5, Frame_Counter = 0;

//For boss
bool bossSpawned = false;
bool gameWon = false;  // add as a global variable


// =====================================================
// ===== Load Map Frames =====
void Image_Loader() {
	char path[100];
	for (int i = 0; i < MAP_1_FRAMES; i++) {
		sprintf_s(path, "Map/Level_1/Pic_%d.jpg", i + 1);
		Map_1_Frames[i] = iLoadImage(path);
	}
	for (int i = 0; i < MAP_2_FRAMES; i++) {
		sprintf_s(path, "Map/Level_2/Pic_%d.jpg", i + 1);
		Map_2_Frames[i] = iLoadImage(path);
	}
	Transition_BG = iLoadImage("FrontPage/Transition.png");
	Load_Boss_Images();
}

// ===== Animate Map =====
void Frame_updater() {
	Frame_Counter++;
	if (Frame_Counter >= Frame_Delay) {
		Frame_Counter = 0;
		Image_Index += Direction;
		int maxFrames = (currentMap == 1) ? MAP_1_FRAMES : MAP_2_FRAMES;
		if (Image_Index == maxFrames - 1 || Image_Index == 0)
			Direction *= -1;
	}
}

// ===== Level 1 to 2 Transition Timer =====
void Level_Transition_Timer() {
	if (levelTransition) {
		transitionTimer--;
		if (transitionTimer <= 0) {
			levelTransition = false;

			// Switch to Level 2
			currentMap = 2;
			Image_Index = 0;
			Direction = 1;
			Frame_Counter = 0;

			// Reset Yellow Unit
			yellowUnit.x = 500;
			yellowUnit.y = 300;
			yellowUnitHealth = MAX_HEALTH;

			// Reset Level 2 timer
			timeOver = false;
			isGameOver = false;

			// Generate Level 2 spawn points
			fireEnemyCount = fireEnemyCountLevel2;
			Generate_Level2_SpawnPoints();

			// Reset Fire enemies health
			for (int i = 0; i < fireEnemyCount; i++)
				enemyHealth[i] = 3;
		}
	}
}

// ===== Mouse Click =====
void iMouse(int button, int state, int mx, int my) {
	printf("%d , %d\n", mx, my);
	if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {

		if (menu == 1) {
			if (mx >= 255 && mx <= 472) {
				if (my >= 331 && my <= 400) menu = 2;
				else if (my >= 230 && my <= 300) menu = 3;
				else if (my >= 131 && my <= 200) exit(0);
			}
		}

		if (menu == 2 && !isGameOver) {
			if (!confirmExit && mx >= EXIT_BTN_X && mx <= EXIT_BTN_X + EXIT_BTN_W &&
				my >= EXIT_BTN_Y && my <= EXIT_BTN_Y + EXIT_BTN_H) {
				confirmExit = true;
			}

			if (!yellowUnit.isAttacting) {
				yellowUnit.isAttacting = true;
				yellowUnit.attactFrameIndex = 0;
				yellowUnit.attactFrameCounter = 0;
				yellowUnit.isMoving = false;
				Check_YellowUnit_Attack(); // Check fire enemies

				// Check boss attack only if boss is spawned and alive
				if (bossSpawned && boss.isAlive) {
					Check_YellowUnit_Attack_Boss();
				}
			}
		}

		if (confirmExit) {
			if (mx >= 540 && mx <= 640 && my >= 370 && my <= 410) {
				menu = 1;
				confirmExit = false;
			}
			else if (mx >= 700 && mx <= 800 && my >= 370 && my <= 410) {
				confirmExit = false;
			}
		}

		if (menu == 3) {
			if (mx >= 50 && mx <= 150 && my >= 50 && my <= 90) menu = 1;
		}
	}
}

// ===== General Timer =====
void finish_Level_Timer() {
	if (menu == 2 && !isGameOver && !timeOver) {
		if (currentMap == 1) {
			if (level1_Timer > 0) level1_Timer--;
			else {
				timeOver = true;
				isGameOver = true;
			}
		}
		else if (currentMap == 2) {
			if (level2_Timer > 0) level2_Timer--;
			else {
				timeOver = true;
				isGameOver = true;
			}
		}
	}
}

// ===== Mouse Move =====
void iMouseMove(int mx, int my) {}
void iPassiveMouseMove(int mx, int my) {
	hoverStart = (mx >= 255 && mx <= 472 && my >= 331 && my <= 400);
	hoverInstructions = (mx >= 255 && mx <= 472 && my >= 230 && my <= 300);
	hoverExit = (mx >= 255 && mx <= 472 && my >= 131 && my <= 200);
}

// ===== Keyboard =====
void iKeyboard(unsigned char key) {
	if (key == 'a') Move_Yellow_Unit(-10, 0, currentMap);
	else if (key == 'd') Move_Yellow_Unit(10, 0, currentMap);
	else if (key == 'w') Move_Yellow_Unit(0, 10, currentMap);
	else if (key == 's') Move_Yellow_Unit(0, -10, currentMap);
}

void iSpecialKeyboard(unsigned char key) {
	if (key == GLUT_KEY_RIGHT) Move_Yellow_Unit(10, 0, currentMap);
	else if (key == GLUT_KEY_LEFT) Move_Yellow_Unit(-10, 0, currentMap);
	else if (key == GLUT_KEY_UP) Move_Yellow_Unit(0, 10, currentMap);
	else if (key == GLUT_KEY_DOWN) Move_Yellow_Unit(0, -10, currentMap);
}

// ===== Draw =====
void iDraw() {
	iClear();

	// ----- Main Menu -----
	if (menu == 1) {
		iShowBMP(0, 0, "FrontPage/background.bmp");
		iShowBMP(106, 69, "FrontPage/menu.bmp");

		iShowBMP2(hoverStart ? 250 : 255, hoverStart ? 325 : 330, "FrontPage/button.bmp", 255);
		iShowBMP2(hoverInstructions ? 250 : 255, hoverInstructions ? 225 : 230, "FrontPage/button.bmp", 255);
		iShowBMP2(hoverExit ? 250 : 255, hoverExit ? 125 : 130, "FrontPage/button.bmp", 255);

		iSetColor(hoverStart ? 255 : 0, hoverStart ? 255 : 0, 0);
		iText(315, 357, "Start Game", GLUT_BITMAP_TIMES_ROMAN_24);

		iSetColor(hoverInstructions ? 0 : 0, hoverInstructions ? 255 : 0, 0);
		iText(312, 258, "Instructions", GLUT_BITMAP_TIMES_ROMAN_24);

		iSetColor(hoverExit ? 255 : 0, 0, 0);
		iText(338, 158, "Exit", GLUT_BITMAP_TIMES_ROMAN_24);
	}

	// ----- Game Screen -----
	if (menu == 2) {
		int* mapFrames = (currentMap == 1) ? Map_1_Frames : Map_2_Frames;
		int maxFrames = (currentMap == 1) ? MAP_1_FRAMES : MAP_2_FRAMES;
		iShowImage(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, mapFrames[Image_Index]);

		// Draw Timer
		iSetColor(255, 255, 255);
		char timerText[50];
		if (currentMap == 1)
			sprintf_s(timerText, "Time Left: %d", level1_Timer);
		else if (currentMap == 2)
			sprintf_s(timerText, "Time Left: %d", level2_Timer);
		iText(50, 60, timerText, GLUT_BITMAP_TIMES_ROMAN_24);

		// Draw player
		Draw_Yellow_Unit();
		Draw_Yellow_Unit_Health();
		Draw_Yellow_Unit_Score();

		// ----- Level 1 Logic -----
		if (currentMap == 1 && !levelTransition) {
			Update_Archer_frame();
			Draw_Archers();

			Draw_Fire();
			Update_Fire_frame();
			Move_All_Fire_Enemies(currentMap);



			// Check if all Fire enemies are dead
			bool allFireDead = true;
			for (int i = 0; i < fireEnemyCount; i++)
			if (enemyHealth[i] > 0)
				allFireDead = false;

			// Trigger transition to Level 2
			if (allFireDead) {
				levelTransition = true;
				transitionTimer = 3;
				sprintf_s(transitionText, "Congratulations!! You have made it to Level 2!");
			}
		}

		// ----- Level 2 Logic -----
		if (currentMap == 2) {
			Update_Archer_Attack_Frame();
			for (int i = 0; i < MAX_ARCHER; i++)
				Draw_Archer_Attack(i);

			Draw_Fire();
			Update_Fire_frame();
			Move_All_Fire_Enemies(currentMap);

			// Spawn boss only after all Level 2 Fire enemies are dead
			bool allFireDeadLevel2 = true;
			for (int i = 0; i < fireEnemyCount; i++)
			if (enemyHealth[i] > 0)
				allFireDeadLevel2 = false;

			if (allFireDeadLevel2 && !bossSpawned) {
				bossSpawned = true;
				// Initialize boss for Level 2
				boss.isWalking = true;
				boss.attackCurrentFrame = 0;
				boss.attackFrameCounter = 0;
				boss.walkCurrentFrame = 0;
				boss.walkFrameCounter = 0;
				boss.x = 1039;
				boss.y = 473;
				boss.facingRight = true;
			}

			if (bossSpawned) {
				Move_Boss_Toward_YellowUnit();
				Update_Boss_Frame();
				Draw_Boss();
			}

			if (bossSpawned && boss.isAlive == false) {
				gameWon = true; // player won
			}

		}

		// ----- Player attack -----
		if (yellowUnit.isAttacting)
			Check_YellowUnit_Attack();

		if (yellowUnitHealth <= 0)
			isGameOver = true;

		// ----- Level transition -----
		if (levelTransition) {
			iShowImage(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Transition_BG);
			iSetColor(97, 54, 17);
			iText(SCREEN_WIDTH / 2 - 300, SCREEN_HEIGHT / 2, transitionText, GLUT_BITMAP_TIMES_ROMAN_24);
		}

		// ----- Exit button -----
		iSetColor(200, 0, 0);
		iFilledRectangle(EXIT_BTN_X, EXIT_BTN_Y, EXIT_BTN_W, EXIT_BTN_H);
		iSetColor(255, 255, 255);
		iText(EXIT_BTN_X + 30, EXIT_BTN_Y + 12, "Exit", GLUT_BITMAP_HELVETICA_18);

		if (gameWon) {
			iSetColor(0, 0, 0);
			iFilledRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
			iShowImage(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Transition_BG);
			iSetColor(0, 255, 0);
			iText(SCREEN_WIDTH / 2 - 150, SCREEN_HEIGHT / 2, "YOU WON!! CONGRATULATIONS", GLUT_BITMAP_TIMES_ROMAN_24);
		}


		// ----- Confirm Exit -----
		if (confirmExit) {
			iSetColor(0, 0, 0);
			iFilledRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

			iSetColor(200, 200, 200);
			iFilledRectangle(400, 300, 500, 200);

			iSetColor(0, 0, 0);
			iText(520, 420, "Do you want to exit?", GLUT_BITMAP_TIMES_ROMAN_24);

			iSetColor(0, 200, 0);
			iFilledRectangle(540, 370, 100, 40);
			iSetColor(255, 255, 255);
			iText(565, 382, "Yes", GLUT_BITMAP_HELVETICA_18);

			iSetColor(200, 0, 0);
			iFilledRectangle(700, 370, 100, 40);
			iSetColor(255, 255, 255);
			iText(730, 382, "No", GLUT_BITMAP_HELVETICA_18);
		}

		// ----- Game Over -----
		if (isGameOver) {
			iSetColor(0, 0, 0);
			iFilledRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
			iSetColor(255, 0, 0);
			iText(SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT / 2, "GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24);

			if (timeOver)

				iText(SCREEN_WIDTH / 2 - 120, SCREEN_HEIGHT / 2 - 120, "Time Over!! You Lost!!", GLUT_BITMAP_TIMES_ROMAN_24);

			else
				iText(SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT / 2 - 100, "TRY AGAIN :)", GLUT_BITMAP_TIMES_ROMAN_24);
		}
	}

	// ----- Instructions -----
	if (menu == 3) {
		iSetColor(245, 222, 179);
		iFilledRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
		iSetColor(0, 0, 0);
		iText(500, 650, "Game Instructions", GLUT_BITMAP_TIMES_ROMAN_24);
		iText(100, 580, "1. Use arrow keys or WASD to move your character.", GLUT_BITMAP_HELVETICA_18);
		iText(100, 550, "2. Press mouse click to attack enemies.", GLUT_BITMAP_HELVETICA_18);
		iText(100, 520, "3. Avoid enemy attacks and survive as long as possible.", GLUT_BITMAP_HELVETICA_18);
		iText(100, 490, "4. The red Exit button returns you to main menu.", GLUT_BITMAP_HELVETICA_18);
		iText(100, 460, "5. Defeat all enemies to win.", GLUT_BITMAP_HELVETICA_18);

		iSetColor(200, 0, 0);
		iFilledRectangle(50, 50, 100, 40);
		iSetColor(255, 255, 255);
		iText(75, 62, "Back", GLUT_BITMAP_HELVETICA_18);
	}
}

// ===== Main =====
int main() {
	if (Music_On) {
		PlaySound("Music/pirate.wav", NULL, SND_LOOP | SND_ASYNC);
	}

	iInitialize(SCREEN_WIDTH, SCREEN_HEIGHT, "Tiny Swords");

	Image_Loader();
	Load_Yellow_Unit_Images();
	Load_Archer();
	Load_Fire(currentMap);
	
	iSetTimer(70, Frame_updater);
	iSetTimer(70, Update_Yellow_Unit_Frame);
	iSetTimer(100, Update_Movement_Timer);
	iSetTimer(70, Update_Boss_Frame);
	iSetTimer(1000, finish_Level_Timer);
	iSetTimer(1000, Level_Transition_Timer);
	iSetTimer(70, UpdateDamageCooldown);

	iStart();
	return 0;
}