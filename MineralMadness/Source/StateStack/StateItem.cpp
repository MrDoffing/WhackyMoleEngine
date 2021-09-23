#include "pch.h"
#include "StateItem.h"
#include "StateStack.h"

void StateItem::pop_all()
{
	m_request = std::make_shared<Request<EmptyStateItem>>(RequestBase::Type::POP_ALL, false);
}

StateItem::StateItem(std::string name)
{
	m_name = name;
}

StateItem::~StateItem() {}

std::shared_ptr<RequestBase> StateItem::popRequest()
{
	if (m_request.get() != nullptr) {
		std::shared_ptr<RequestBase> ret = m_request;
		m_request.reset();
		return ret;
	}
	else
		return std::shared_ptr<RequestBase>();
}

void StateItem::pop_one(bool restart) {
	m_request = std::make_shared<Request<EmptyStateItem>>(RequestBase::Type::POP_ONE, restart);
}

std::string StateItem::getStateAsString() const {
	return m_name;
}