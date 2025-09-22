#ifndef BOSS_H
#define BOSS_H
#define BOSS_ANIMATION_FRAMES 15
#define BOSS_WALK_FRAMES 12
#define BOSS_WIDTH 150
#define BOSS_HEIGHT 150
#define BOSS_LIFE_BAR_WIDTH 150
#define BOSS_LIFE_BAR_HEIGHT 15
int bossTeleportTimer = 0;          // Counts frames for teleport
#define BOSS_TELEPORT_INTERVAL 600 // 3 seconds at 60 FPS

typedef struct {
	int attackFrames[BOSS_ANIMATION_FRAMES];
	int attackCurrentFrame;
	int attackFrameDelay;
	int attackFrameCounter;
	int walkFrames[BOSS_WALK_FRAMES];
	int walkCurrentFrame;
	int walkFrameDelay;
	int walkFrameCounter;
	int x, y;
	bool facingRight;
	bool reverseAnimation;
	bool isWalking;
	int reactionTimer;
	int maxHealth;
	int currentHealth;
	bool isAlive;
} Boss;

Boss boss = {
	{ 0 }, 0, 30, 0,
	{ 0 }, 0, 40, 0,      // Reduced walkFrameDelay from 40 to 8 for smoother animation
	1039, 473,           // Spawn position as requested
	true, false, false,
	0,
	10, 10,
	true
};

// Load Boss images
void Load_Boss_Images() {
	char path[100];
	for (int i = 0; i < BOSS_ANIMATION_FRAMES; i++) {
		sprintf_s(path, "Character/Boss/BossAttack/Boss_%d.png", i + 1);
		boss.attackFrames[i] = iLoadImage(path);
	}
	for (int i = 0; i < BOSS_WALK_FRAMES; i++) {
		sprintf_s(path, "Character/Boss/Bosswalk/Boss_%d.png", i + 1);
		boss.walkFrames[i] = iLoadImage(path);
	}
}

// Update Boss animation frames
void Update_Boss_Frame() {
	if (!boss.isAlive) return;

	if (boss.isWalking) {
		// Reset attack animation when switching to walking
		boss.reverseAnimation = false;
		boss.attackCurrentFrame = 0;
		boss.attackFrameCounter = 0;

		boss.walkFrameCounter++;
		if (boss.walkFrameCounter >= boss.walkFrameDelay) {
			boss.walkFrameCounter = 0;
			boss.walkCurrentFrame++;
			if (boss.walkCurrentFrame >= BOSS_WALK_FRAMES)
				boss.walkCurrentFrame = 0;
		}
	}
	else {
		// Reset walk animation when switching to attacking
		boss.walkCurrentFrame = 0;
		boss.walkFrameCounter = 0;

		boss.attackFrameCounter++;
		if (boss.attackFrameCounter >= boss.attackFrameDelay) {
			boss.attackFrameCounter = 0;
			if (!boss.reverseAnimation) {
				boss.attackCurrentFrame++;
				if (boss.attackCurrentFrame >= BOSS_ANIMATION_FRAMES) {
					boss.attackCurrentFrame = BOSS_ANIMATION_FRAMES - 1;
					boss.reverseAnimation = true;
				}
			}
			else {
				boss.attackCurrentFrame--;
				if (boss.attackCurrentFrame < 0) {
					boss.attackCurrentFrame = 0;
					boss.reverseAnimation = false;
				}
			}
		}
	}
}

// Boss movement

void Move_Boss_Toward_YellowUnit() {
	if (!boss.isAlive) return;

	// --- Calculate distance to Yellow Unit ---
	int dx = (yellowUnit.x + YELLOW_UNIT_WIDTH / 2) - (boss.x + BOSS_WIDTH / 2);
	int dy = (yellowUnit.y + YELLOW_UNIT_HEIGHT / 2) - (boss.y + BOSS_HEIGHT / 2);
	double distance = sqrt((double)dx*dx + (double)dy*dy);

	// --- Boss teleport timer logic ---
	static int bossCloseTimer = 0; // counts frames while boss is close to Yellow Unit
	const int TELEPORT_DELAY = 600; // 4 seconds at 60 FPS

	if (distance <= 25) {
		bossCloseTimer++;
		if (bossCloseTimer >= TELEPORT_DELAY) {
			bossCloseTimer = 0;

			int newX, newY;
			int attempts = 0;
			do {
				newX = rand() % SCREEN_WIDTH;
				newY = rand() % SCREEN_HEIGHT;
				attempts++;
			} while (!IsInsidePolygon(newX, newY, 2) && attempts < 100); // ensure inside level 2 land

			if (attempts < 100) {
				boss.x = newX;
				boss.y = newY;
				boss.facingRight = (rand() % 2) == 0; // random facing after teleport
			}
		}
	}
	else {
		bossCloseTimer = 0; // reset timer if boss is far
	}

	// --- Existing boss movement toward Yellow Unit ---
	if (distance > 25) { // Walking mode
		boss.isWalking = true;

		if (boss.reactionTimer > 0) {
			boss.reactionTimer--;
		}
		else {
			boss.reactionTimer = rand() % 20 + 10; // random delay

			double maxSpeed = 2.0;
			double minSpeed = 0.5;
			double speedFactor = minSpeed + (maxSpeed - minSpeed) * (distance / 500.0);
			if (speedFactor > maxSpeed) speedFactor = maxSpeed;
			if (speedFactor < minSpeed) speedFactor = minSpeed;

			int moveX = (int)(dx * 0.02 * speedFactor);
			int moveY = (int)(dy * 0.02 * speedFactor);
			if (moveX == 0 && dx != 0) moveX = (dx > 0) ? 1 : -1;
			if (moveY == 0 && dy != 0) moveY = (dy > 0) ? 1 : -1;

			int randomOffsetX = (rand() % 3) - 1; // -1,0,1
			int randomOffsetY = (rand() % 3) - 1;

			boss.x += moveX + randomOffsetX;
			boss.y += moveY + randomOffsetY;

			if (moveX != 0) boss.facingRight = (moveX > 0);
		}

		// Reset attack animation
		boss.attackCurrentFrame = 0;
		boss.attackFrameCounter = 0;
		boss.reverseAnimation = false;
	}
	else { // Attack mode
		boss.isWalking = false;
		boss.walkCurrentFrame = 0;
		boss.walkFrameCounter = 0;

		if (yellowUnitHealth > 0 && canTakeDamage) {
			yellowUnitHealth -= 1.5; // Boss attack damage
			canTakeDamage = false;
			damageCooldownTimer = 20;
		}
	}
}





// Yellow Unit attacks the Boss
void Check_YellowUnit_Attack_Boss() {
	if (!boss.isAlive) return;

	int attackRangeX = 80;
	int attackRangeY = 80;
	int attackX = yellowUnit.facingRight ? yellowUnit.x + YELLOW_UNIT_WIDTH : yellowUnit.x - attackRangeX;
	int attackY = yellowUnit.y;

	int bossX = boss.x;
	int bossY = boss.y;

	if (bossX + BOSS_WIDTH > attackX && bossX < attackX + attackRangeX &&
		bossY + BOSS_HEIGHT > attackY && bossY < attackY + attackRangeY) {

		if (boss.currentHealth > 0) {
			boss.currentHealth--;

			if (boss.currentHealth <= 0) {
				boss.isAlive = false;
				boss.isWalking = false;
				boss.attackCurrentFrame = 0;
				boss.walkCurrentFrame = 0;
				increaseYellowUnitScore(); // Give score for defeating boss
			}
		}
	}
}

// Draw Boss
void Draw_Boss() {
	if (!boss.isAlive) return;

	int frameToDraw = boss.isWalking ? boss.walkCurrentFrame : boss.attackCurrentFrame;
	if (boss.facingRight) {
		iShowImage(boss.x, boss.y, BOSS_WIDTH, BOSS_HEIGHT,
			boss.isWalking ? boss.walkFrames[frameToDraw] : boss.attackFrames[frameToDraw]);
	}
	else {
		iShowImage(boss.x + BOSS_WIDTH, boss.y, -BOSS_WIDTH, BOSS_HEIGHT,
			boss.isWalking ? boss.walkFrames[frameToDraw] : boss.attackFrames[frameToDraw]);
	}

	// Draw Boss life bar above boss
	int barX = boss.x;
	int barY = boss.y + BOSS_HEIGHT + 10; // 10 pixels above boss
	int lifeWidth = (int)((double)boss.currentHealth / boss.maxHealth * BOSS_LIFE_BAR_WIDTH);

	// Draw red background
	iSetColor(255, 0, 0);
	iFilledRectangle(barX, barY, BOSS_LIFE_BAR_WIDTH, BOSS_LIFE_BAR_HEIGHT);

	// Draw green life
	iSetColor(0, 255, 0);
	iFilledRectangle(barX, barY, lifeWidth, BOSS_LIFE_BAR_HEIGHT);

	// Optional: draw border
	iSetColor(0, 0, 0);
	iRectangle(barX, barY, BOSS_LIFE_BAR_WIDTH, BOSS_LIFE_BAR_HEIGHT);
}

#endif // BOSS_H