#pragma once
#include "Identifier.h"
#include "GameObject.h"

class InstantiatorBase {
public:
	ClassID cid = CLASS_ID_NULL;
	virtual std::shared_ptr<GameObject> create() = 0;
	virtual ~InstantiatorBase() = default;
};

template<class CLASS> 
class InstantiatorObject : public InstantiatorBase {
public:
	InstantiatorObject() {
		InstantiatorBase::cid = Identifier::GetClassID<CLASS>();
	}
	std::shared_ptr<GameObject> create() override {
		return std::make_shared<CLASS>();
	}
};

class IdentifierInstantiator {
private:
	static IdentifierInstantiator m_this;

	std::map<ClassID, std::shared_ptr<InstantiatorBase>> m_instantiators;

	template<typename CLASS>
	static bool createIfClass(ClassID cid, std::shared_ptr<GameObject>& obj);

	template<class CLASS>
	void registerClass();

	IdentifierInstantiator();
public:
	static std::shared_ptr<GameObject> Create(ClassID cid);
};

template<typename CLASS>
inline bool IdentifierInstantiator::createIfClass(ClassID cid, std::shared_ptr<GameObject>& obj)
{
	if (cid == Identifier::GetClassID<CLASS>()) {
		obj = std::make_shared<CLASS>();
		return true;
	}
	return false;
}

template<class CLASS>
inline void IdentifierInstantiator::registerClass()
{
	std::shared_ptr<InstantiatorBase> instantator = std::make_shared<InstantiatorObject<CLASS>>();
	std::pair<ClassID, std::shared_ptr<InstantiatorBase>> pair(instantator->cid, instantator);
	m_instantiators.insert(pair);
}
