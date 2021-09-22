#pragma once

class StateItem;

class RequestBase {
public:
	bool m_restart = false;
	enum class Type { PUSH, POP_ONE, POP_MULTI, POP_ALL, NONE } m_type = Type::NONE;

	virtual std::shared_ptr<StateItem> createState() const = 0;
	virtual bool checkState(std::shared_ptr<StateItem> state) const = 0;

	RequestBase(RequestBase::Type type = Type::NONE, bool restart = false) {
		m_type = type;
		m_restart = restart;
	}
};
template<typename STRUCT>
class Request : public RequestBase {
public:
	std::shared_ptr<StateItem> createState() const override {
		// If this compile error occurs, then the state stack probably tries to push/pop an invalid template class that doesnt inherit from Stateitem!
		return std::make_shared<STRUCT>();
	}
	bool checkState(std::shared_ptr<StateItem> state) const override {
		return dynamic_cast<STRUCT*>(state.get()) != nullptr;
	}
	Request(RequestBase::Type type = RequestBase::Type::NONE, bool restart = false) : RequestBase(type, restart) {}
};

class StateItem {
private:
	std::string m_name = "NotSet";
protected:
	std::shared_ptr<RequestBase> m_request;

	/* Add state to stack*/
	template<typename STRUCT>
	void push();
	/* Go to previous state */
	void pop_one(bool restart);
	/* Jump back to state */
	template<typename STRUCT>
	void pop_multi(bool restart);
	/* Clear stack */
	void pop_all();

public:
	StateItem(std::string name);
	virtual ~StateItem();

	std::string getStateAsString() const;

	/* Initilize class. Is called upon class creation */
	virtual void init() = 0;
	virtual void update(double dt) = 0;
	virtual void draw() = 0;
	virtual void drawUI() = 0;
	virtual void play() = 0;
	virtual void pause() = 0;
	virtual void restart() = 0;

	std::shared_ptr<RequestBase> popRequest();

};

class EmptyStateItem : public StateItem {
public:
	void init() override {}
	void update(double dt) override {}
	void draw() override {}
	void drawUI() override {}
	void play() override {}
	void pause() override {}
	void restart() override {}
	EmptyStateItem() : StateItem("EmptyStateItem") { }
};

template<typename STRUCT>
void StateItem::push()
{
	m_request = std::make_shared<Request<STRUCT>>(RequestBase::Type::PUSH, false);
}

template<typename STRUCT>
void StateItem::pop_multi(bool restart) {
	m_request = std::make_shared<Request<STRUCT>>(RequestBase::Type::POP_MULTI, restart);
}