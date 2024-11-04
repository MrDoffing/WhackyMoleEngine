#include "pch.h"
#include "StateItem.h"
#include "StateStack.h"

void StateItem::pop_all()
{
	m_requests.push_back(std::make_shared<Request<EmptyStateItem>>(RequestBase::Type::POP_ALL, false));
}

StateItem::StateItem(std::string name)
{
	m_name = name;
}

StateItem::~StateItem() {}

std::shared_ptr<RequestBase> StateItem::popRequest()
{
	if (m_requests.size() != 0) {
		std::shared_ptr<RequestBase> ret = m_requests.front();
		m_requests.pop_front();
		return ret;
	}
	else
		return std::shared_ptr<RequestBase>();
}

void StateItem::pop_one(bool restart)
{
	m_requests.push_back(std::make_shared<Request<EmptyStateItem>>(RequestBase::Type::POP_ONE, restart));
}

std::string StateItem::getStateAsString() const
{
	return m_name;
}