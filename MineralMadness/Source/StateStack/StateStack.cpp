#include "pch.h"
#include "StateStack.h"

StateItem* StateStack::CurrentState() const { return m_stack.back().get(); }

void StateStack::handleRequest() {
	if (!isEmpty()) {
		StateItem* item = CurrentState();
		StateItem::Request request = item->popRequest();
		if (request.type == StateItem::Request::Type::PUSH) {
			push(request.state);
		}
		else if (request.type == StateItem::Request::Type::POP) {
			if (request.state == StateItem::State::Size)
				pop(request.restart);
			else
				pop(request.state, request.restart);
		}
		else {
			// Empty request
		}
	}
}

void StateStack::NotifyStack(bool pushed) const {
	std::string msg = "State Stack: ";
	for (size_t i = 0; i < m_stack.size(); i++) {
		msg += m_stack[i]->getStateAsString();
		if (i < m_stack.size() - 1)
			msg += " -> ";
	}
	std::cout << msg << (pushed ? " (Pushed)" : " (Popped)") << std::endl;
}

void StateStack::update(double dt) {
	if (!isEmpty()) {
		if (m_pushedBeforeUpdate) {
			dt = 0; // remove dt accumulation from loading
			m_pushedBeforeUpdate = false;
		}
		CurrentState()->update(dt);
	}
}

void StateStack::draw() {
	if (!isEmpty())
		CurrentState()->draw();
}

void StateStack::drawUI() {
	if (!isEmpty())
		CurrentState()->drawUI();
}

void StateStack::push(StateItem::State state) {
	std::shared_ptr<StateItem> item;
	switch (state) {
		case StateItem::PlayState:
			item = std::make_shared<PlayState>();
			break;
		case StateItem::MenuState:
			item = std::make_shared<MenuState>();
			break;
		case StateItem::LoadingState:
			item = std::make_shared<LoadingState>();
			break;
		case StateItem::EndRoundState:
			item = std::make_shared<EndRoundState>();
			break;
		case StateItem::SettingsState:
			item = std::make_shared<SettingsState>();
			break;
		case StateItem::StartState:
			item = std::make_shared<StartState>();
			break;
		case StateItem::LobbyState:
			item = std::make_shared<LobbyState>();
			break;
		case StateItem::CreditsState:
			item = std::make_shared<CreditsState>();
			break;
	}
	if (item.get() != nullptr) {
		//pause
		if (m_stack.size() > 0)
			m_stack.back()->pause();
		//insert
		m_stack.push_back(item);
		//init
		m_stack.back()->init();
		//play
		m_stack.back()->play();
		//notify
		NotifyStack(true);

		m_pushedBeforeUpdate = true;
	}
}

void StateStack::pop(bool restart) {
	if (m_stack.size() > 0)
		m_stack.pop_back();
	if (m_stack.size() > 0) {
		m_stack.back()->play();
		if (restart) {
			m_stack.back()->restart();
		}
	}
	NotifyStack(false);
}

void StateStack::pop(StateItem::State state, bool restart) {
	while (m_stack.size() > 0 && m_stack.back()->getState() != state)
		m_stack.pop_back();
	if (m_stack.size() > 0) {
		m_stack.back()->play();
		if (restart)
			m_stack.back()->restart();
	}
	NotifyStack(false);
}

bool StateStack::isEmpty() const { return m_stack.size() == 0; }
