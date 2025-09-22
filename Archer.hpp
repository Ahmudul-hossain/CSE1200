#ifndef ARCHER_H 
#define ARCHER_H 

#include "Fire.hpp"



#define ARCHER_IDLE_FRAME 6 
#define ARCHER_ATTACT_FRAME 8 
#define SCREEN_WIDTH 1280 
#define SCREEN_HEIGHT 720 
#define ARCHER_WIDTH 110 
#define ARCHER_HEIGHT 110 
#define MAX_ARCHER 7 



// ===== Arrow Definitions =====
#define MAX_ARROWS 10
#define ARROW_SPEED 15
int arrowImage;
//===============================
int direction = 1;


// Variables for attack frssme animation

int attackDirection = 1;
int currentAttactFrame = 0;
int attackframeDelay = 500;
int attactFeameCounter = 0;
///------------------------------------///


typedef struct {
	int x, y;
} Archer_Pos;


typedef struct {
	int idleFrames[ARCHER_IDLE_FRAME];
	int attactFrames[ARCHER_ATTACT_FRAME];
	int currentFrame;
	int frameDelay;
	int frameCounter;
} Archer;

typedef struct{
	int x, y;
	bool active;
	int targetX, targetY;
}Arrow;


Arrow arrows[MAX_ARROWS] = { 0 };

Archer_Pos position[MAX_ARCHER] = {
	{ 493, 437 },
	{ 652, 568 },
	{ 812, 535 },
	{ 1017, 224 },
	{ 925, 203 },
	{ 437, 518 },
	{ 406, 312 },
};


void load_Arrow() {
	arrowImage = iLoadImage("Character/Archer/Arrow.png");
}



void Shoot_Arrow(int archerIndex) {
	// Find a free arrow slot
	for (int i = 0; i < MAX_ARROWS; i++) {
		if (!arrows[i].active) {
			// Set starting position at archer center
			arrows[i].x = position[archerIndex].x;
			arrows[i].y = position[archerIndex].y;
			arrows[i].active = true;

			// Pick a random Fire enemy that is alive
			int targetIndex = rand() % MAX_FIRE;
			while (enemyHealth[targetIndex] <= 0) {
				targetIndex = rand() % MAX_FIRE;
			}

			arrows[i].targetX = spawnPoints[targetIndex][0] + FIRE_WIDTH / 2;
			arrows[i].targetY = spawnPoints[targetIndex][1] + FIRE_HEIGHT / 2;

			break; // only shoot one arrow per attack
		}
	}
}

void Update_Arrows() {
	for (int i = 0; i < MAX_ARROWS; i++) {
		if (!arrows[i].active) continue;

		int dx = arrows[i].targetX - arrows[i].x;
		int dy = arrows[i].targetY - arrows[i].y;
		double dist = sqrt((double)dx * dx + dy * dy);

		if (dist < ARROW_SPEED) {
			arrows[i].x = arrows[i].targetX;
			arrows[i].y = arrows[i].targetY;

			// Check collision with Fire enemies
			for (int j = 0; j < MAX_FIRE; j++) {
				if (enemyHealth[j] <= 0) continue;
				int ex = spawnPoints[j][0];
				int ey = spawnPoints[j][1];
				if (arrows[i].x > ex && arrows[i].x < ex + FIRE_WIDTH &&
					arrows[i].y > ey && arrows[i].y < ey + FIRE_HEIGHT) {
					enemyHealth[j]--;
					if (enemyHealth[j] < 0) enemyHealth[j] = 0;
					break;
				}
			}
			arrows[i].active = false;
		} else {
			arrows[i].x += int(dx / dist * ARROW_SPEED);
			arrows[i].y += int(dy / dist * ARROW_SPEED);
		}
	}
}

// === Draw arrows ===
void Draw_Arrows() {
	for (int i = 0; i < MAX_ARROWS; i++) {
		if (arrows[i].active) {
			iShowImage(arrows[i].x - 16, arrows[i].y - 16, 32, 32, arrowImage);
		}
	}
}

Archer archer = {
	{ 0 },
	{ 0 },
	0,      // currentFrame 
	5,      // frameDelay 
	0       // frameCounter 
};




void Update_Archer_Attack_Frame() {
	attactFeameCounter++;

	if (attactFeameCounter >= attackframeDelay) {
		attactFeameCounter = 0;

		currentAttactFrame = currentAttactFrame + attackDirection;

		if (currentAttactFrame >= 8) {
			currentAttactFrame = 8 - 2;
			attackDirection = -1;
		}
		else if (currentAttactFrame < 0) {
			attackDirection = 1;
			currentAttactFrame = 0;
			currentAttactFrame = 1;
		}

		// === Arrow shooting logic ===
		if (currentAttactFrame == 1) {  // shoot at a specific attack frame
			for (int i = 0; i < MAX_ARCHER; i++) {
				// Find a free arrow slot
				for (int j = 0; j < MAX_ARROWS; j++) {
					if (!arrows[j].active) {
						arrows[j].x = position[i].x;
						arrows[j].y = position[i].y;
						arrows[j].active = true;

						// Pick a random live Fire enemy
						int targetIndex = rand() % MAX_FIRE;
						while (enemyHealth[targetIndex] <= 0) {
							targetIndex = rand() % MAX_FIRE;
						}

						arrows[j].targetX = spawnPoints[targetIndex][0] + FIRE_WIDTH / 2;
						arrows[j].targetY = spawnPoints[targetIndex][1] + FIRE_HEIGHT / 2;
						break;
					}
				}
			}
		}
	}
}


void Draw_Archer_Attack(int index) {

	int centerX = position[index].x - (ARCHER_WIDTH / 2);
	int centerY = position[index].y - (ARCHER_HEIGHT / 2);

	iShowImage(centerX, centerY, ARCHER_WIDTH, ARCHER_HEIGHT, archer.attactFrames[currentAttactFrame]);
}
void Load_Archer() {
	char path[100];
	for (int i = 0; i < ARCHER_IDLE_FRAME; i++) {
		sprintf_s(path, "Character/Archer/Idle/Archer_%d.png", i + 1);
		archer.idleFrames[i] = iLoadImage(path);
	}

	for (int i = 0; i< 8; i++) {
		sprintf_s(path, "Character/Archer/Attact/Archer_%d.png", i + 1);
		archer.attactFrames[i] = iLoadImage(path);
	}
}

void Update_Archer_frame() {
	archer.frameCounter++;

	if (archer.frameCounter >= archer.frameDelay) {
		archer.frameCounter = 0;
		archer.currentFrame += direction;

		if (archer.currentFrame >= ARCHER_IDLE_FRAME) {
			archer.currentFrame = ARCHER_IDLE_FRAME - 2;
			direction = -1;
		}
		else if (archer.currentFrame < 0) {
			archer.currentFrame = 1;
			direction = 1;
		}
	}
}

void Draw_Archers() {
	for (int i = 0; i < MAX_ARCHER; i++) {
		// Center the archer of given coordinates 
		int centerX = position[i].x - (ARCHER_WIDTH / 2);
		int centerY = position[i].y - (ARCHER_HEIGHT / 2);
		iShowImage(centerX, centerY, ARCHER_WIDTH, ARCHER_HEIGHT, archer.idleFrames[archer.currentFrame]);
	}
}

#endif