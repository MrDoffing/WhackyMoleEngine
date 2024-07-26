#pragma once

typedef UINT32 ECS_ID;

class ECS_Entity {
private:
	friend class Scene;

	struct Component {
		ECS_ID id = 0;
		void* ptr = nullptr;
	};

	static UINT32 s_componentCounter;
	std::vector<Component> m_components;

private:
	template<typename COMPONENT>
	static ECS_ID GetID() {
		static ECS_ID idGenerator = (ECS_ID)s_componentCounter++;
		return idGenerator;
	}

public:

	template<typename COMPONENT>
	bool hasComponent() {
		ECS_ID id = GetID<COMPONENT>();
		for (Component i_c : m_components)
		{
			if (i_c.id == id)
				return true;
		}
		return false;
	}

	template<typename COMPONENT>
	COMPONENT* getComponent() {
		ECS_ID id = GetID<COMPONENT>();
		for (Component i_c : m_components)
		{
			if (i_c.id == id)
				return static_cast<COMPONENT*>(i_c.ptr);
		}
		return nullptr;
	}

	template<typename COMPONENT>
	void addComponent(COMPONENT* cRef) {
		if (hasComponent<COMPONENT>())
			return; // early return

		ECS_ID id = GetID<COMPONENT>();
		m_components.push_back({ id, static_cast<void*>(cRef) });
	}
};
