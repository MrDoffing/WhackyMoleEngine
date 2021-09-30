#include "pch.h"
#include "L_System.h"

/*	Alphabet table							Macro Table
 ___________________________________				 _________________________________________________________
| F | Move forward		            |				| C | A curve											  |
|---|-------------------------------|				|---|-----------------------------------------------------|
| R | Yaw clockwise		            |				| H | A vertical ascent that returns to horizontal		  |
|---|-------------------------------|				|---|-----------------------------------------------------|
| L | Yaw counterclockwise          |				| Q | A branching structure that generates a room		  |
|---|-------------------------------|				|---|-----------------------------------------------------|
| U | Pitch up			            |				| T | Similar to the H symbol, but splits into two curves |
|---|-------------------------------|				|---|-----------------------------------------------------|
| D | Pitch down	                |				| I | Represents a straightline							  |
|---|-------------------------------|				----------------------------------------------------------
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

bool L_System::isAtomic(char c)
{
	return (c - 'F') * (c - 'R') * (c - 'L') * (c - 'U') * (c - 'D') * (c - 'O') * (c - 'A') * (c - 'B') * (c - 'S') * (c - 'Z') * (c - '0') * (c - '[') * (c - ']') == 0;
}

L_System::L_System()
{
}

L_System::~L_System()
{
}

void L_System::createBasicRuleSet()
{
	std::vector<Rule> ruleSet;
	ruleSet.push_back(Rule('C', "RFRF"));
	ruleSet.push_back(Rule('H', "UUFDD"));
	ruleSet.push_back(Rule('Q', "O[RFLFF][LFRFF]AFFF"));
	ruleSet.push_back(Rule('T', "[UUUFDFDFD]DDDFUFUFU"));
	ruleSet.push_back(Rule('I', "FFF"));

	m_ruleSet.insert(m_ruleSet.end(), ruleSet.begin(), ruleSet.end());
}

void L_System::createTestRuleSet()
{
	std::vector<Rule> ruleSet;
	ruleSet.push_back(Rule('X', "XY"));
	ruleSet.push_back(Rule('Y', "X"));

	m_ruleSet.insert(m_ruleSet.end(), ruleSet.begin(), ruleSet.end());

}

std::string L_System::getSentence()
{
	return m_sentence;
}

void L_System::setSentence(std::string axiom)
{
	m_sentence = axiom;
}

void L_System::runIteration(int iterations)
{
	for (size_t iGenerations = 0; iGenerations < iterations; iGenerations++)
	{
		std::string next = "";
		for (std::string::iterator iter = m_sentence.begin(), end = m_sentence.end(); iter != end; iter++)
		{
			// if atomic
			if (isAtomic(*iter))
			{
				next.push_back(*iter);
			}
			else {
				// Check which rule
				for (size_t iRule = 0; iRule < m_ruleSet.size(); iRule++)
				{
					if (*iter == m_ruleSet[iRule].a)
					{
						next.append(m_ruleSet[iRule].b);
						break;
					}
				}
			}
		}
		m_sentence = next;
		m_generation++;
	}
}
