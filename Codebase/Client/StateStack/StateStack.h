#pragma once
#include "StateItem.h"

class StateStack {
private:
	std::string m_title = "";
	std::vector<std::shared_ptr<StateItem>> m_stack;

	bool m_pushedBeforeUpdate = false;

	/* returns active state */
	//StateItem* CurrentState() const;
	void notifyStackPush() const;
	void notifyStackPop() const;

	/* Add state to stack*/
	void push(const RequestBase* request);
	/* Go to previous state */
	void pop_one(const RequestBase* request);
	/* Jump back to state */
	void pop_multi(const RequestBase* request);

	/* Handle specific request */
	void handleRequest(const RequestBase* request);

public:
	/* returns active state */
	StateItem* CurrentState() const;

	/* Fetch request from active state and handle it */
	void handleRequest();
	/* Call update for active state */
	void update(double dt);
	/* Call draw for active state */
	void draw();
	/* Call drawUI for active state */
	void drawUI();

	/* Add state to stack*/
	template<typename STRUCT>
	void push();
	/* Go to previous state */
	void pop_one(bool restart);
	/* Jump back to state */
	template<typename STRUCT>
	void pop_multi(bool restart);
	/* Clear state stack */
	void pop_all();

	/* Returns true if stack is empty */
	bool isEmpty() const;

	StateStack(std::string title);
};

template<typename STRUCT>
inline void StateStack::push()
{
	Request<STRUCT> request(RequestBase::Type::PUSH);
	push(&request);
}

template<typename STRUCT>
inline void StateStack::pop_multi(bool restart)
{
	Request<STRUCT> request(RequestBase::Type::POP_MULTI, restart);
	pop_multi(&request);
}
