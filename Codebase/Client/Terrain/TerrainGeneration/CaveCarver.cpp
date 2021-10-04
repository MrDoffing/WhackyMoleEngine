#include "pch.h"
#include "CaveCarver.h"

/*	Alphabet table						Macro Table
 ___________________________________	 _________________________________________________________
| F | Move forward		            |	| C | A curve											  |
|---|-------------------------------|	|---|-----------------------------------------------------|
| R | Yaw clockwise		            |	| H | A vertical ascent that returns to horizontal		  |
|---|-------------------------------|	|---|-----------------------------------------------------|
| L | Yaw counterclockwise          |	| Q | A branching structure that generates a room		  |
|---|-------------------------------|	|---|-----------------------------------------------------|
| U | Pitch up			            |	| T | Similar to the H symbol, but splits into two curves |
|---|-------------------------------|	|---|-----------------------------------------------------|
| D | Pitch down	                |	| I | Represents a straightline							  |
|---|-------------------------------|	----------------------------------------------------------
| O | Increase the angle	        |
|---|-------------------------------|
| A | Decrease the angle	        |
|---|-------------------------------|
| B | Step increase		            |
|---|-------------------------------|
| S | Step decrease		            |
|---|-------------------------------|
| Z | The tip of a branch	        |
|---|-------------------------------|
| 0 | Stop connecting other branches|
|---|-------------------------------|
|[ ]| Start/End branch              |
------------------------------------
*/

void CaveCarver::createStructurePoints(std::string str, float3 startPos, float3 dir)
{
	struct Turtle
	{
		Transformation transform;
		float speed = 0.4f;
		float angle = 0.5f;
		float radius = 0.4f;	// how large the ball will be later
	} turtle;

	turtle.transform.setPosition(startPos);
	turtle.transform.lookTo(dir);

	float angleIncrement = 3.14f * 0.1f;
	float speedIncrement = 0.1f;

	std::vector<Turtle> turtleStack;

	for (std::string::iterator iter = str.begin(), end = str.end(); iter != end; iter++)
	{
		// Only atomic instructions are processed
		// If any macros are left, they are ignored
		switch (*iter)
		{
		case 'F':
			turtle.transform.move(turtle.transform.getForward() * turtle.speed);
			m_structurePoints.push_back(StructurePoint(turtle.transform.getPosition(), turtle.speed));
			break;
		case 'R':
			turtle.transform.rotateY(turtle.angle);
			break;
		case 'L':
			turtle.transform.rotateY(-turtle.angle);
			break;
		case 'U':
			turtle.transform.rotateX(-turtle.angle);
			break;
		case 'D':
			turtle.transform.rotateX(turtle.angle);
			break;
		case 'O':
			turtle.angle += angleIncrement;
			break;
		case 'A':
			turtle.angle -= angleIncrement;
			break;
		case 'B':
			turtle.speed += speedIncrement;
			break;
		case 'S':
			turtle.speed -= speedIncrement;
			break;
		case 'Z':
			/* dunno.Maybe clarifying that this is a branch tip should save it
			and then later connect the branch tips ?
			 */
			break;
		case '0':
			// dunno. Maybe invalidating following 'Z's? 
			break;
		case '[':
			turtleStack.push_back(turtle);
			break;
		case ']':
			turtle = turtleStack.back();
			turtleStack.pop_back();
		}
	}

}

void CaveCarver::carveData(MarchingCubeHandler& mc)
{
	std::vector<StructurePoint>::iterator iter;
	std::vector<StructurePoint>::iterator end;
	const TERRAINDATATYPE damage = 180;


	float minX = 1000.f, maxX = 0.f, minY = 1000.f, maxY = 0.f, minZ = 1000.f, maxZ = 0.f;
	for (size_t i = 0, size = m_structurePoints.size(); i < size; i++)
	{
		minX = min(minX, m_structurePoints[i].pos.x);
		maxX = max(maxX, m_structurePoints[i].pos.x);
		minY = min(minY, m_structurePoints[i].pos.y);
		maxY = max(maxY, m_structurePoints[i].pos.y);
		minZ = min(minZ, m_structurePoints[i].pos.z);
		maxZ = max(maxZ, m_structurePoints[i].pos.z);
	}

	// scale all structure points' positions to not be close or outside terrain edges 
	
	float3 target = mc.getScale() * 0.1f;
	float3 targetMax = mc.getScale() * 0.9f;
	float3 offsetToZero = -float3(minX, minY, minZ);

	// if out of bounds X
	if (minX < target.x || maxX > targetMax.x)
	{
		if (maxX - minX > targetMax.x - target.x) // needs rescaling
		{
			for (size_t i = 0, size = m_structurePoints.size(); i < size; i++)
			{
				// move min to origo
				m_structurePoints[i].pos.x += offsetToZero.x;

				// rescale
				m_structurePoints[i].pos.x *= (targetMax.x - target.x) / (maxX - minX);

				// move min to target
				m_structurePoints[i].pos.x += target.x;
			}
		}
		else // just move to symmetry
		{
			// adjust targetMin
			float diff = maxX - minX;
			target.x = (mc.getScale().x - diff) * 0.5f;

			// move min to new targetMin
			for (size_t i = 0, size = m_structurePoints.size(); i < size; i++)
			{
				m_structurePoints[i].pos.x += target.x - minX;
			}
		}
	}

	// if out of bounds Y
	if (minY < target.y || maxY > targetMax.y)
	{
		if (maxY - minY > targetMax.y - target.y) // needs rescaling
		{
			for (size_t i = 0, size = m_structurePoints.size(); i < size; i++)
			{
				// move min to origo
				m_structurePoints[i].pos.y += offsetToZero.y;

				// rescale
				m_structurePoints[i].pos.y *= (targetMax.y - target.y) / (maxY - minY);

				// move min to target
				m_structurePoints[i].pos.y += target.y;
			}
		}
		else // just move to symmetry
		{
			// adjust targetMin
			float diff = maxY - minY;
			target.y = (mc.getScale().y - diff) * 0.5f;

			// move min to new targetMin
			for (size_t i = 0, size = m_structurePoints.size(); i < size; i++)
			{
				m_structurePoints[i].pos.y += target.y - minY;
			}
		}
	}

	// if out of bounds Z
	if (minZ < target.z || maxZ > targetMax.z)
	{
		if (maxZ - minZ > targetMax.z - target.z) // needs rescaling
		{
			for (size_t i = 0, size = m_structurePoints.size(); i < size; i++)
			{
				// move min to origo
				m_structurePoints[i].pos.z += offsetToZero.z;

				// rescale
				m_structurePoints[i].pos.z *= (targetMax.z - target.z) / (maxZ - minZ);

				// move min to target
				m_structurePoints[i].pos.z += target.z;
			}
		}
		else // just move to symmetry
		{
			// adjust targetMin
			float diff = maxZ - minZ;
			target.z = (mc.getScale().z - diff) * 0.5f;

			// move min to new targetMin
			for (size_t i = 0, size = m_structurePoints.size(); i < size; i++)
			{
				m_structurePoints[i].pos.z += target.z - minZ;
			}
		}
	}

	// finaly, carve out terrain
	for (size_t i = 0, size = m_structurePoints.size(); i < size; i++)
	{
		mc.damageSphere(m_structurePoints[i].pos, m_structurePoints[i].radius, damage);
	}
}
