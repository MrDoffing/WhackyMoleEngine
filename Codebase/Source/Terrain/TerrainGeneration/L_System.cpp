#include "pch.h"
#include "L_System.h"
#include "JsonCpp/include/json/json.h"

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
|---|-------------------------------|				Own added macros
| A | Decrease the angle	        |
|---|-------------------------------|				J | general travel
| B | Step increase		            |				K | branching
|---|-------------------------------|
| S | Step decrease		            |
|---|-------------------------------|
|[ ]| Start/End branch              |
------------------------------------
*/

bool L_System::isAtomic(char c)
{
	switch (c)
	{
	case 'F':
	case 'R':
	case 'L':
	case 'U':
	case 'D':
	case 'O':
	case 'A':
	case 'B':
	case 'S':
	case '[':
	case ']':
	case '(':
	case ')':
	case '{':
	case '}':
	case '0':
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
	case '8':
	case '9':
		return true;
	default:
		return false;
	}
}

L_System::L_System()
{
}

L_System::~L_System()
{
}

void L_System::createBasicRuleSet()
{
	// Several variations of the macros
	std::string C[] =
	{
		"RFRF", "LFLF","RFRFRFRF", "LFLFLFLF", "LUFLFLD", "LDFLFLU", "RUFRFRD", "RDFRFRU",
	};
	std::string H[] =
	{
		"UFFFD", "UUFFDD", "UUUFDDD", "UUUFFFDDD",
	};
	std::string Q[] =
	{
		"O[RFLFF][LFRFF]AFFF", "[ORA[LLFFF]F[LLFFF]F[LLFFF]F[LLFFF]F]L", "[C][C]F[CC]F[C]F",
	};
	std::string T[] =
	{
		"UUU[LFDFRRDFLD]RFDFLLDFRD"
	};
	std::string I[] =
	{
		"F", "FF", "FFF", "SFFFFFFFB", "[FFFFFFFFF]UUUUBF[DDDDFFFFFFFF]FSDDDDFFFFFFFFF"
	};

	std::string J[] =
	{
		"IC", "CC", "H", "T", "TC"
	};
	std::string K[] =
	{
		"QQQ[JJJJK][LLLDJJJK]RRRRUJJJK", "QQ[JJJJK]RRRRDJJUJK", "QQ[JJJK]UJJDJK"
	};

	std::vector<std::string> vec;
	std::vector<Rule> ruleSet;

	vec.assign(C, C + sizeof(C) / sizeof(*C));
	ruleSet.push_back(Rule('C', vec));

	vec.assign(H, H + sizeof(H) / sizeof(*H));
	ruleSet.push_back(Rule('H', vec));

	vec.assign(Q, Q + sizeof(Q) / sizeof(*Q));
	ruleSet.push_back(Rule('Q', vec));

	vec.assign(T, T + sizeof(T) / sizeof(*T));
	ruleSet.push_back(Rule('T', vec));

	vec.assign(I, I + sizeof(I) / sizeof(*I));
	ruleSet.push_back(Rule('I', vec));

	vec.assign(J, J + sizeof(J) / sizeof(*J));
	ruleSet.push_back(Rule('J', vec));

	vec.assign(K, K + sizeof(K) / sizeof(*K));
	ruleSet.push_back(Rule('K', vec));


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
				bool foundRule = false;
				for (size_t iRule = 0; iRule < m_ruleSet.size(); iRule++)
				{
					if (*iter == m_ruleSet[iRule].a)
					{
						next.append(m_ruleSet[iRule].getB());
						foundRule = true;
						break;
					}
				}
				if (!foundRule) {
					next.push_back(*iter); // insert unknown symbols
				}
			}
		}
		m_sentence = next;
		m_generation++;
	}
}

bool L_System::unrollSentence()
{
	bool succeded = true;
	auto ASSERT_EXPR = [&](bool expr) { succeded &= expr; return !succeded; };

	std::string next = "";
	std::stack<size_t> indexStack;
	std::string& s = m_sentence;
	for (size_t idx = 0; idx < s.length(); idx++)
	{
		if (s[idx] == '(') {
			indexStack.push(idx);
		}
		else if (s[idx] == ')') {
			if (ASSERT_EXPR(!indexStack.empty()))
				break;
			const size_t startIdx = indexStack.top();
			indexStack.pop();
			const size_t subStartIdx = startIdx + 1;
			const size_t subEndIdx = idx - 1;
			if (ASSERT_EXPR(subStartIdx <= subEndIdx))
				break;
			idx++;
			if (ASSERT_EXPR(idx < m_sentence.length() && s[idx] == '{'))
				break;
			std::string numbStr = "";
			idx++;
			while (idx < m_sentence.length() && s[idx] >= '0' && s[idx] <= '9') {
				numbStr.push_back(s[idx]);
				idx++;
			}
			if (ASSERT_EXPR(idx < m_sentence.length() && s[idx] == '}'))
				break;
			if (ASSERT_EXPR(numbStr.length() > 0))
				break;
			const size_t endIdx = idx;
			const std::string subStr = s.substr(subStartIdx, subEndIdx - subStartIdx + 1);
			s.erase(startIdx, endIdx - startIdx + 1);
			int unrollCount = std::stoi(numbStr);
			for (size_t iUnroll = 0; iUnroll < unrollCount; iUnroll++)
				s.insert(startIdx, subStr.c_str());
			idx = startIdx + subStr.length() * unrollCount - 1;
		}
	}
	ASSERT_EXPR(indexStack.empty());
	if (!succeded) {
		LOG_WARNING("Failed unrolling sentence!");
	}
	return succeded;
}

std::string L_System::runSentence(std::string axiom, int iterations)
{
	setSentence(axiom);
	runIteration(iterations);
	unrollSentence();
	return m_sentence;
}

void L_System::readRulesFromJson(std::string path)
{
	std::ifstream file(path);
	if (!file.is_open())
	{
		ErrorLogger::logError("Failed to open file: " + path);
		return;
	}
	Json::Value node_root;
	try {
		file >> node_root;
	}
	catch (const std::exception& e) {
		ErrorLogger::logError("Failed to parse JSON file: " + path + " with error: " + e.what());
		return;
	}

	m_ruleSet.clear();
	const Json::Value& node_rules = node_root["rules"];
	assert(node_rules.isObject());
	Json::Value::Members rules_members = node_rules.getMemberNames();
	for (std::string member : rules_members)
	{
		assert(member.length() == 1);
		const Json::Value& node_rule = node_rules.get(member, Json::Value());
		assert(node_rule.isArray());
		m_ruleSet.push_back(L_System::Rule(member[0], std::vector<std::string>()));
		for (size_t iSet = 0; iSet < node_rule.size(); iSet++)
		{
			std::string setStr = node_rule.get(iSet, "").asString();
			m_ruleSet.back().b.push_back(setStr);
		}
	}
}

void L_System::imgui_rules()
{
	const bool rulesOpen = ImGui::TreeNode("Rules");
	const std::string rulesPopupId = std::string("Rules");
	if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
		ImGui::OpenPopup(rulesPopupId.c_str());
	}
	if (ImGui::BeginPopup(rulesPopupId.c_str())) {
		const std::string newRulePopupId = std::string("New Rule");
		if (ImGui::Button("New Rule")) {
			ImGui::OpenPopup(newRulePopupId.c_str());
		}
		if (ImGui::BeginPopup(newRulePopupId.c_str())) {
			static std::string newRuleName;
			if (ImGui::InputText("Rule Id", &newRuleName, ImGuiInputTextFlags_EnterReturnsTrue)) {
				if (newRuleName.length() == 1) {
					m_ruleSet.push_back(Rule(newRuleName[0], std::string()));
					newRuleName = "";
					ImGui::CloseCurrentPopup();
				}
			}
			ImGui::EndPopup();
		}
		ImGui::EndPopup();
	}
	if (rulesOpen) {
		for (size_t iRule = 0; iRule < m_ruleSet.size(); iRule++)
		{
			Rule& rule = m_ruleSet[iRule];
			const std::string tnodeId = std::string("Rule: ") + rule.a;
			const std::string tnodePopupId = std::string("rule ") + std::to_string(iRule);
			const bool treeOpen = ImGui::TreeNode(tnodeId.c_str());
			if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
				ImGui::OpenPopup(tnodePopupId.c_str());
			}
			if (ImGui::BeginPopup(tnodePopupId.c_str())) {
				{
					std::string newPopupId = std::string("New Set");
					if (ImGui::Button("New Set")) {
						rule.b.push_back(std::string());
						ImGui::CloseCurrentPopup();
					}
				}
				{
					if (ImGui::Button("Del Rule")) {
						m_ruleSet.erase(m_ruleSet.begin() + iRule);
						iRule--;
						ImGui::CloseCurrentPopup();
					}
				}
				ImGui::EndPopup();
			}
			if (treeOpen) {
				for (size_t iSet = 0; iSet < rule.b.size(); iSet++)
				{
					ImGui::InputText(std::to_string(iSet).c_str(), &rule.b[iSet]);
					const std::string popupId = std::to_string(iSet) + "##" + rule.a;
					if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
						ImGui::OpenPopup(popupId.c_str());
					}
					if (ImGui::BeginPopup(popupId.c_str())) {
						ImGui::Text("Delete this set?");
						if (ImGui::Button("Yes")) {
							// delete the set
							rule.b.erase(rule.b.begin() + iSet);
							iSet--;
							ImGui::CloseCurrentPopup();
						}
						if (ImGui::Button("No")) {
							ImGui::CloseCurrentPopup();
						}
						ImGui::EndPopup();
					}
				}
				ImGui::TreePop();
			}
		}
		ImGui::TreePop();
	}
}
