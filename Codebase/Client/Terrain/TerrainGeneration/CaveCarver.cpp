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
	const float damage = 180;
	for (iter = m_structurePoints.begin(), end = m_structurePoints.end(); iter != end; iter++)
	{
		mc.damageSphere(iter->pos, iter->radius, damage);
	}
}
