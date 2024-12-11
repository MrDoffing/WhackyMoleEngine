#include "pch.h"
#include "StateStack.h"

StateItem* StateStack::CurrentState() const { return m_stack.back().get(); }

void StateStack::notifyStackPush() const
{
	std::string msg = "State Stack(" + m_title + "): ";
	for (size_t i = 0; i < m_stack.size(); i++)
	{
		msg += m_stack[i]->getStateAsString();
		if (i < m_stack.size() - 1)
			msg += " -> ";
	}
	std::cout << msg << " (Pushed)" << std::endl;
}

void StateStack::notifyStackPop() const
{
	std::string msg = "State Stack: ";
	for (size_t i = 0; i < m_stack.size(); i++)
	{
		msg += m_stack[i]->getStateAsString();
		if (i < m_stack.size() - 1)
			msg += " -> ";
	}
	std::cout << msg << " (Popped)" << std::endl;
}

void StateStack::handleRequest()
{
	if (!isEmpty())
	{
		StateItem* item = CurrentState();
		std::deque<std::shared_ptr<RequestBase>> requests;
		std::shared_ptr<RequestBase> request = item->popRequest();
		while (request != nullptr)
		{
			requests.push_back(request);
			request = item->popRequest();
		}
		size_t nrOfRequests = requests.size();
		for (size_t i = 0; i < nrOfRequests; i++)
		{
			handleRequest(requests.front().get());
			requests.pop_front();
		}
	}
}

void StateStack::handleRequest(const RequestBase* request)
{
	if (request == nullptr)
		return;
	switch (request->m_type)
	{
	case RequestBase::Type::PUSH:
		push(request);
		break;
	case RequestBase::Type::POP_ONE:
		pop_one(request);
		break;
	case RequestBase::Type::POP_MULTI:
		pop_multi(request);
		break;
	case RequestBase::Type::POP_ALL:
		pop_all();
		break;
	case RequestBase::Type::NONE:
		// Do nothing
		break;
	}
}

void StateStack::update(double dt)
{
	handleRequest();
	if (!isEmpty())
	{
		if (m_pushedBeforeUpdate)
		{
			dt = 0; // remove dt accumulation from loading
			m_pushedBeforeUpdate = false;
		}
		CurrentState()->update(dt);
	}
}

void StateStack::draw()
{
	if (!isEmpty())
		CurrentState()->draw();
}

void StateStack::drawUI()
{
	if (!isEmpty())
		CurrentState()->drawUI();
}

void StateStack::pop_one(bool restart)
{
	Request<EmptyStateItem> request(RequestBase::Type::POP_ONE, restart);
	pop_one(&request);
}

void StateStack::push(const RequestBase* request)
{
	// Create Item
	std::shared_ptr<StateItem> item = request->createState();
	// Handle Stack
	if (item.get() != nullptr)
	{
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
		notifyStackPush();

		m_pushedBeforeUpdate = true;
	}
}

void StateStack::pop_multi(const RequestBase* request)
{
	while (m_stack.size() > 0 && !request->checkState(m_stack.back())) {
		m_stack.back()->destruct();
		m_stack.pop_back();
	}
	if (m_stack.size() > 0)
	{
		m_stack.back()->play();
		if (request->m_restart)
			m_stack.back()->restart();
	}
	notifyStackPop();
}

void StateStack::pop_one(const RequestBase* request)
{
	if (m_stack.size() > 0) {
		m_stack.back()->destruct();
		m_stack.pop_back();
	}
	if (m_stack.size() > 0)
	{
		m_stack.back()->play();
		if (request->m_restart)
		{
			m_stack.back()->restart();
		}
	}
	notifyStackPop();
}

void StateStack::pop_all()
{
	while (!m_stack.empty())
	{
		m_stack.back()->destruct();
		m_stack.pop_back();
	}
}

bool StateStack::isEmpty() const { return m_stack.size() == 0; }

StateStack::StateStack(std::string title)
{
	m_title = title;
}
