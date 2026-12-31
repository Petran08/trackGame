#pragma once
#include <raylib.h>
#include <cmath>
#include <cstdlib>
#include <raymath.h>
#include "matrice.h"
#include "physics.h"
#include "trackData.h"
#include <vector>
#include "skidmark.h"

enum class actions {
	ACCEL,
	BRAKE,
	STEER,
	RESPAWN,
	RESTART,
	MENU
};

enum class state {
	MENU,
	TRACK_EDIT,
	TRACK
};

struct Sphere {
	Vector3 center = Vector3Zero(), localCenter;
	float radius, collisionRadius;//collisionRadius will be used later when calculating the suspension position
	int blockIdCol;
	bool touching;
	float pushDist;
};

struct Collision {
	Vector3 avgNormal;//average normal of the collision
	unsigned int colBlockIds[10];//ids of the blocks that collided with the car
	short int type = 0;//collision type(0-no coll, 1-floor, 2-forward wall, 3-right wall, 4-back wall, 5-left wall, 6-ceiling)
};

class car
{
public:
	Vector3 position = Vector3{ 0.0f, 3.0f, 0.0f};
	Vector3 angle = Vector3Zero(), oldAngle = Vector3Zero();
	float targetAngleY = 0.0f;
	Vector3 up = { 0.0f, 1.0f, 0.0f }, right = { 0.0f, 0.0f, 1.0f }, forward = {1.0f, 0.0f, 0.0f};
	float lateralSpeed = 0.0f;
	float steeringHold = 0.0f;
	float lateraldecelFactor = 0.0f;
	
	Vector3 targetNormal = Vector3Zero();
	int bumpFrames = 0;
	Collision collisions[3];//collisions for floor, wall and roof
	Vector3 angleMovement = Vector3Zero();//for the bump

	bool falling;//if the car is falling to ignore gravitiy and change collision a bit
	int fallFramesCounter = 0;//if falling for 20 frames, the make falling true
	
	double speed = 0, displaySpeed = 0;//first is in u/f(units/frame), second is in km/h
	short int gear = 1;
	float rpm = 0;
	int accelCooldown = 0;//cooldown for accelerating after gear change
	float rpmAccel[8] = {-3.5f, 10.0f, 6.0f, 4.0f, 2.5f, 1.0f, 0.8f, 0.6f};//R 1 2 3 4 5 6 7
	float minSpeed[8] = { 0.0f, 0.0f, 150.0f, 300.0f, 450.0f, 600.0f, 750.0f, 900.0f };//R 1 2 3 4 5 6 7
	float slidingDecel = 0.0f;//how much to slow down, depends on lateral speed, measured in rpm
	
	std::vector<Skidmark> skidmarks;

	Vector3 previousLeft;
	Vector3 previousRight;
	Vector3 previousFrontLeft;
	Vector3 previousFrontRight;

	bool wasSliding = false;

	float trnAmnt;

	float actionArray[10] = { 0 };

	Model model;
	std::vector<Sphere> collisionSpheres;

	car() {
		Sphere temp;
		temp.radius = 0.19f;
		temp.collisionRadius = 0.35f;
		temp.localCenter = Vector3{ 0.8f, 0.1f, 0.4f };
		temp.center = Vector3{ 0.8f, 0.1f, 0.4f };
		collisionSpheres.push_back(temp);
		temp.localCenter = Vector3{ 0.8f, 0.1f, -0.4f };
		temp.center = Vector3{ 0.8f, 0.1f, -0.4f };
		collisionSpheres.push_back(temp);
		temp.localCenter = Vector3{ -0.8f, 0.1f, 0.4f };
		temp.center = Vector3{ -0.8f, 0.1f, 0.4f };
		collisionSpheres.push_back(temp);
		temp.localCenter = Vector3{ -0.8f, 0.1f, -0.4f };
		temp.center = Vector3{ -0.8f, 0.1f, -0.4f };
		collisionSpheres.push_back(temp);
	}

	void resetCar(SkidmarkRenderer& skidmarkRenderer)
	{
		position = Vector3{ 0.0f, 3.0f, 0.0f };
		angle = Vector3Zero();
		oldAngle = Vector3Zero();
		up = { 0.0f, 1.0f, 0.0f }, right = { 0.0f, 0.0f, 1.0f }, forward = { 1.0f, 0.0f, 0.0f };
		collisionSpheres.clear();
		Sphere temp;
		temp.radius = 0.19f;
		temp.collisionRadius = 0.35f;
		temp.localCenter = Vector3{ 0.8f, 0.1f, 0.4f };
		temp.center = Vector3{ 0.8f, 0.1f, 0.4f };
		collisionSpheres.push_back(temp);
		temp.localCenter = Vector3{ 0.8f, 0.1f, -0.4f };
		temp.center = Vector3{ 0.8f, 0.1f, -0.4f };
		collisionSpheres.push_back(temp);
		temp.localCenter = Vector3{ -0.8f, 0.1f, 0.4f };
		temp.center = Vector3{ -0.8f, 0.1f, 0.4f };
		collisionSpheres.push_back(temp);
		temp.localCenter = Vector3{ -0.8f, 0.1f, -0.4f };
		temp.center = Vector3{ -0.8f, 0.1f, -0.4f };
		collisionSpheres.push_back(temp);
		gear = 1;
		rpm = 0;
		fallFramesCounter = 0;
		falling = false;
		bumpFrames = 0;
		targetAngleY = 0.0f;
		accelCooldown = 0;
		lateralSpeed = 0.0f;
		skidmarks.clear();	
		wasSliding = false;
		steeringHold = 0.0f;
		skidmarkRenderer.Clear();
		lateraldecelFactor = 0.0f;
		slidingDecel = 0.0f;
	}
	
	/*void updateCollisionSpheresPos()
	{
		for (auto& s : collisionSpheres)
		{
			//yzx
			s.localCenter = Vector3RotateByAxisAngle(s.localCenter, up, angle.y - oldAngle.y);
			s.localCenter = Vector3RotateByAxisAngle(s.localCenter, right, angle.z - oldAngle.z);
			s.localCenter = Vector3RotateByAxisAngle(s.localCenter, forward, angle.x - oldAngle.x);

			s.center = Vector3Add(position, s.localCenter);
		}
	}*/

	void updateCollisionSpheresPos()
	{
		for (auto& s : collisionSpheres)
		{
			Vector3 offset = Vector3Zero();

			offset = Vector3Add(offset, Vector3Scale(forward, s.localCenter.x));
			offset = Vector3Add(offset, Vector3Scale(up, s.localCenter.y));
			offset = Vector3Add(offset, Vector3Scale(right, s.localCenter.z));

			s.center = Vector3Add(position, offset);
		}
	}

	void newCarAxisUpdate() 
	{
		//y
		forward = Vector3RotateByAxisAngle(forward, up, angle.y - oldAngle.y);
		right = Vector3RotateByAxisAngle(right, up, angle.y - oldAngle.y);
		//z
		forward = Vector3RotateByAxisAngle(forward, right, angle.z - oldAngle.z);
		up = Vector3RotateByAxisAngle(up, right, angle.z - oldAngle.z);
		//x
		up = Vector3RotateByAxisAngle(up, forward, angle.x - oldAngle.x);
		right = Vector3RotateByAxisAngle(right, forward, angle.x - oldAngle.x);
	}
	
	bool collisionCheck(trackData track, short int sphereId, Vector3& normal, float& pushDist, int& blockId, Vector3& pushNormal)
	{
		bool collided = false;
		float dist = 10000.0f, pushDistT;
		Vector3 normalT = up, pushN = up;
		Sphere sp = collisionSpheres[sphereId];
		collisionSpheres[sphereId].touching = false;
		for (int i = 0; i < track.blocks.size(); i++)
		{
			block b = track.blocks[i];
			if (Vector3DistanceSqr(sp.center, b.position) <= (b.size + 0.5) * (b.size + 0.5) && b.placed)
			{
				float distToBlock = Vector3DistanceSqr(position, b.position);

				Matrix rotation = MatrixRotateY(DEG2RAD * b.rotation);
				Matrix translation = MatrixTranslate(b.position.x, b.position.y, b.position.z);

				Matrix transform = MatrixMultiply(rotation, translation);

				bool hit = CheckCollisionSphereMesh(sp.center, sp.radius, sp.collisionRadius, position, b.blockModel.meshes[0], transform, normalT, pushDistT, pushN);

				if (hit)
				{
					collisionSpheres[sphereId].blockIdCol = b.blockID;
					collisionSpheres[sphereId].touching = true;
					collided = true;
					if (distToBlock < dist)
					{
						dist = distToBlock;
						normal = normalT;
						pushDist = pushDistT;
						pushNormal = pushN;
						blockId = i;
					}
					//std::cout << "wheel " << sphereId << " hit with block at : " << b.position.x << ' ' << b.position.y << ' ' << b.position.z << '\n';
					//std::cout << "normal: " << normal.x << ' ' << normal.y << ' ' << normal.z << '\n';
				}
			}
		}
		return collided;
	}

	void updateCollision(trackData track)
	{
		Vector3 normal = up, averageNormal = Vector3Zero(), pushNormal = up, pushN = up;
		float spheresTouch = 0;
		float maxPushDist = 0;

		for (int i = 0; i < collisionSpheres.size(); i++)
		{
			float pushDist = 0;
			int blcId;
			if (collisionCheck(track, i, normal, pushDist, blcId, pushN))
			{
				averageNormal = Vector3Add(averageNormal, normal);
				spheresTouch++;
				if (pushDist > maxPushDist)
				{
					maxPushDist = pushDist;
					pushNormal = normal;
				}
			}
			collisionSpheres[i].pushDist = pushDist;
		}
		if (spheresTouch != 0)
			averageNormal = Vector3{ averageNormal.x / spheresTouch, averageNormal.y / spheresTouch , averageNormal.z / spheresTouch };
		else
			averageNormal = up;

		//std::cout << "averageNormal: " << averageNormal.x << ' ' << averageNormal.y << ' ' << averageNormal.z << '\n';
		//td::cout << "pushDist: " << maxPushDist << "\n\n";

		position = Vector3Add(position, Vector3Scale(pushNormal, maxPushDist));

		//moving the car so up becomes averageNormal

		if (bumpFrames == 0 && Vector3Angle(up, averageNormal) > 0.01f)
		{
			if (falling)
				bumpFrames = 20;//16 to match, 4 to overshoot a little
			else
				bumpFrames = 2;//2 to match
			targetNormal = averageNormal;

			//calculate the angles i need to apply to the car

			if (true)//hitting a floor
			{
				Vector3 forwardProjection = ProjectVectorOntoPlane(targetNormal, right);//project target normal on forward-up plane and calculate the angle needed for movement

				angleMovement.z = (SignedAngle(up, forwardProjection, right)) / 16.0f;

				if (!falling)
					angleMovement.z *= 8.0f;

				angleMovement.z *= -1;

				Vector3 rightProjection = ProjectVectorOntoPlane(targetNormal, forward);//project target normal on right-up plane and calculate the angle needed for movement

				angleMovement.x = (SignedAngle(up, rightProjection, forward)) / 16.0f;

				if (!falling)
					angleMovement.x *= 8.0f;

				angleMovement.x *= -1;
				
				angleMovement.y = 0.0f;
			}
			else if (false)//hitting a wall(add distinction between right forward and their opposites)
			{

			}
			else if (false)//hitting a roof
			{

			}

		}

		if (bumpFrames > 0)
		{
			bumpFrames--;
			angle = Vector3Subtract(angle, angleMovement);
		}

		if (spheresTouch == 0)
		{
			fallFramesCounter++;
			if(fallFramesCounter >= 20)
			{
				falling = true;
			}
		}
		else
		{
			fallFramesCounter = 0;
			falling = false;
		}
		
	}

	void gearUpdate()
	{

		if (rpm >= 3000.0f)//gear up
		{
			gear++;
			rpm -= 2999.999f;
			accelCooldown = 35;
		}
		if (rpm <= 0.0f && gear > 1)//gear down
		{
			gear--;
			rpm += 3000.0f;
			accelCooldown = 35;
		}

		if (gear == 0 && rpm >= 0.0f)//going from reverse to first gear
			gear = 1;

		if (actionArray[int(actions::ACCEL)])//if accelerating
		{
			if (gear == 0)//if pressing forward in reverse gear, apply a quick accel to get fast in 1st gear
				rpm += rpmAccel[1] * 3;
			else if (accelCooldown == 0 && fallFramesCounter == 0)//if in 1st - 7th gear, and no accel cooldown
			{
				if (gear > 5 && targetAngleY != angle.y)//when in 6th or 7th gear and steering
					rpm += rpmAccel[gear] * 2;//apply an acceleration boost, to make driving at high speed less press forward and a bit more risky
				else
					rpm += rpmAccel[gear];//accelerate depending on the gear(the higher the worst the acceleration)
			}
		}
		else if (rpm > 0.0f)//if not pressing up, to decelerate
		{
			rpm -= rpmAccel[gear] + 1.0f;//decelerate slightly quicker than accelerating
		}
		else if (rpm < 0.0f && !actionArray[int(actions::BRAKE)] && gear > 0)//if rpm is negative try to get it to 0, when not braking(get the car to the minimum speed of the gear)(if gear 0, that means the car will accelerate backwards when not holding down, so we avoid it)
		{
			if (rpm > -rpmAccel[gear])//if rpm close to 0, just make it 0
				rpm = 0.0f;
			else//else apply the acceleration of the current gear(faster to gear down and accelerate then staying in the higher gear)
				rpm += rpmAccel[gear];
		}

		if (accelCooldown > 0)
			accelCooldown--;

		if (actionArray[int(actions::BRAKE)])//if braking/accelerating backwards
		{
			if (gear == 1 && rpm <= 0)//if in gear 1 with negative rpm switch to reverse
			{
				gear = 0;
			}
			if (gear == 0 && rpm > -3000.0f && fallFramesCounter == 0)//if in reverse and slower than 150 backwards speed(-3000 rpm) accelerate backwards
				rpm += rpmAccel[gear];
			else if (gear != 0)//if not in reverse and braking, decelerate faster than the backwards acceleration
				rpm += rpmAccel[0] * 2.9f;
		}
		else if (gear == 0)//if not pressing down and in gear 0
		{
			if (rpm > rpmAccel[gear])//if close to 0 rpm make it 0
				rpm = 0.0f;
			else//else accelerate to 0 rpm
				rpm -= rpmAccel[gear];
		}

		if (rpm >= 2000.0f && gear == 7)//limit the car to 1000 speed (2000 rpm in gear 7)
		{
			rpm = 2000.0f;
		}

		if (rpm > 4000)//if rpm too high, make it lower
		{
			rpm -= (rpm - 4000) * 0.08f;
		}
		if (rpm < -500 && gear > 0)//if rpm too low, make it higher
		{
			rpm -= (rpm + 500) * 0.4f;
		}
	}
	
	void updateInputs()
	{
		actionArray[int(actions::ACCEL)] = IsKeyDown(KEY_UP);
		actionArray[int(actions::BRAKE)] = IsKeyDown(KEY_DOWN);
		actionArray[int(actions::STEER)] = IsKeyDown(KEY_LEFT) - IsKeyDown(KEY_RIGHT);
		actionArray[int(actions::RESPAWN)] = IsKeyPressed(KEY_BACKSPACE);
		actionArray[int(actions::MENU)] = IsKeyPressed(KEY_ESCAPE);

		if (IsGamepadAvailable(0))
		{
			actionArray[int(actions::ACCEL)] = ((GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_TRIGGER) + 1.0f) / 2.0f) >= 0.20f ? 1 : 0;
			actionArray[int(actions::BRAKE)] = ((GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_TRIGGER) + 1.0f) / 2.0f) >= 0.20f ? 1 : 0;
			actionArray[int(actions::STEER)] = -GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
			if (fabsf(actionArray[int(actions::STEER)]) < 0.05)
				actionArray[int(actions::STEER)] = 0;
			actionArray[int(actions::RESPAWN)] = IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_TRIGGER_1);
			actionArray[int(actions::MENU)] = IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_LEFT);
		}
	}

	void updatePhysics(Camera& camera, trackData track, state currentState, SkidmarkRenderer& skidmarkRenderer)
	{
		//updateInputs();

		gearUpdate();
		
		displaySpeed = minSpeed[gear] + 150.0f * (rpm / 3000.0f);//calculate the display speed in km/h

		speed = displaySpeed / 1440.0f;//calculate the speed applied to the car

		oldAngle = angle;
		
		angle.y += (targetAngleY - angle.y) * 1.0f;//road grip, will add other surfaces later, with different grip values

		if (speed == 0)
			speed = 1e-10;

		if (speed != 1e-10)
		{
			if(fallFramesCounter == 0)
				targetAngleY += speed / abs(speed) * DEG2RAD * 0.5 * actionArray[int(actions::STEER)];
		}
		else
		{
			angle.x -= speed / abs(speed) * DEG2RAD * 0.5 * (-IsKeyDown(KEY_H) + IsKeyDown(KEY_F));
			angle.z += speed / abs(speed) * DEG2RAD * 0.5 * (-IsKeyDown(KEY_T) + IsKeyDown(KEY_G));
		}

		
		float turnAmount = angle.y - oldAngle.y;

		trnAmnt = turnAmount;

		float steeringInput = actionArray[int(actions::STEER)];

		float steerSliding = 0.5f;//how big the steering to increase steering hold

		if (fabsf(steeringInput) > steerSliding && speed != 1e-10)
			steeringHold += 0.01f * (fabsf(steeringInput) - steerSliding) / (1.0f - steerSliding);//make the steering hold go from 0 to 0.01 depending on the steer value
		else
			steeringHold = 0.0f;

		steeringHold = min(steeringHold, 1.0f);

		lateralSpeed += speed * sinf(turnAmount) * steeringHold;

		lateraldecelFactor += 2 * sinf(turnAmount) * steeringHold;

		//hard coded for now
		float lateralGrip = 0.017f;//dirt? grip

		//lateralGrip = 0.50f;//road grip
		
		if (fabsf(lateralSpeed) >= 0.02)
			slidingDecel = lateraldecelFactor * lateralGrip * rpmAccel[gear] * 100;
		else
			slidingDecel = 0.0f;
		if (accelCooldown == 0)
		{
			if(rpm > 0)
				rpm -= fabsf(slidingDecel);
			else
				rpm += fabsf(slidingDecel);
		}

		if (rpm > 900 && rpm < 1000 && gear == 1 && fabsf(lateralSpeed) >= 0.001 && actionArray[int(actions::ACCEL)])
			rpm = 1000;

		// Road grip reduces sideways movement
		lateralSpeed *= 1 - lateralGrip;

		lateraldecelFactor *= 1 - lateralGrip;

		if (speed == 1e-10)
			lateralSpeed = 0;

		if (fabsf(lateralSpeed) <= 1e-4)
			lateralSpeed = 0;

		if (fabsf(lateraldecelFactor) <= 1e-6)
			lateraldecelFactor = 0;

		bool isSliding = fabsf(lateralSpeed) >= 0.02f;

		// Forward movement
		if(fallFramesCounter == 0)
			position = Vector3Add(position, Vector3Scale(forward, speed));
		else if(forward.y < 0)
			position = Vector3Add(position, Vector3Scale(Vector3{forward.x, 0.0, forward.z}, speed));
		else
			position = Vector3Add(position, Vector3Scale(forward, speed));

		// Sideways movement
		position = Vector3Add(position, Vector3Scale(right, lateralSpeed));

		if(falling)
			position = Vector3Add(position, { 0.0f, -0.1f, 0.0f });//hard coded gravity for now, will update when organizing the code

		if (IsKeyPressed(KEY_SPACE))
			position = Vector3Add(position, Vector3{ 0.0f, 2.5f, 0.0f });

		updateCollision(track);

		newCarAxisUpdate();

		// Rear wheel positions
		Vector3 leftWheel = Vector3Add(
			Vector3Subtract(position, Vector3Scale(forward, 1.0f)),
			Vector3Add(Vector3Scale(right, -0.6f), Vector3Scale(up, 0.02f))
		);

		Vector3 rightWheel = Vector3Add(
			Vector3Subtract(position, Vector3Scale(forward, 1.0f)),
			Vector3Add(Vector3Scale(right, 0.6f), Vector3Scale(up, 0.02f))
		);

		// Front wheel positions
		Vector3 frontLeft = Vector3Add(
			Vector3Add(position, Vector3Scale(forward, 1.0f)),
			Vector3Add(Vector3Scale(right, -0.6f), Vector3Scale(up, 0.02f))
		);

		Vector3 frontRight = Vector3Add(
			Vector3Add(position, Vector3Scale(forward, 1.0f)),
			Vector3Add(Vector3Scale(right, 0.6f), Vector3Scale(up, 0.02f))
		);

		if (isSliding)
		{
			if (wasSliding && fallFramesCounter == 0)
			{
				// Rear tires
				Skidmark mark = { previousLeft, leftWheel, DARKGRAY, up };

				skidmarks.push_back(mark);
				skidmarkRenderer.Add(mark);

				Skidmark mark2 = { previousRight, rightWheel, DARKGRAY, up };

				skidmarks.push_back(mark2);
				skidmarkRenderer.Add(mark2);

				// Front tires
				Skidmark mark3 = { previousFrontLeft, frontLeft, GRAY, up };

				skidmarks.push_back(mark3);
				skidmarkRenderer.Add(mark3);

				Skidmark mark4 = { previousFrontRight, frontRight, GRAY, up };

				skidmarks.push_back(mark4);
				skidmarkRenderer.Add(mark4);
			}

			previousLeft = leftWheel;
			previousRight = rightWheel;

			previousFrontLeft = frontLeft;
			previousFrontRight = frontRight;
		}

		wasSliding = isSliding;

		updateCollisionSpheresPos();

		camera.target = position;
		if (currentState == state::TRACK)
			camera.position = Vector3Add(position, Vector3Add(Vector3Scale(forward, -10), Vector3Scale(up, 7.5)));
		else if (currentState == state::TRACK_EDIT)
			camera.position = Vector3Add(position, Vector3Add(Vector3Scale(forward, -100), Vector3Scale(up, 75)));
		camera.up = up;

		if (actionArray[int(actions::RESPAWN)])
			resetCar(skidmarkRenderer);

	}
};

