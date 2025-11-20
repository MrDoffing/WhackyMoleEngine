#pragma once
#include "DataStream.h"
#include "NetworkUtility.h"
#include "ObjectMessage.h"

namespace MessageBindingUtility {
	class I_NetworkObjectIdentifier {
	public:
		virtual ObjectMessage createInternalMessage(int packetType, NetworkMessageDestination destination, bool reliable = true) const = 0;
		virtual NetworkID getNetworkID() const = 0;
		virtual bool isHost() const = 0;
		virtual bool isConnected() const = 0;
		virtual ~I_NetworkObjectIdentifier() = default;
	};

	static DataStream Encapsule() {
		DataStream params;
		return params;
	}
	template<typename Param1>
	static DataStream Encapsule(const Param1& p1) {
		DataStream params;
		params << p1;
		return params;
	}
	template<typename Param1, typename Param2>
	static DataStream Encapsule(const Param1& p1, const Param2& p2) {
		DataStream params;
		params << p1 << p2;
		return params;
	}
	template<typename Param1, typename Param2, typename Param3>
	static DataStream Encapsule(const Param1& p1, const Param2& p2, const Param3& p3) {
		DataStream params;
		params << p1 << p2 << p3;
		return params;
	}
	template<typename Param1, typename Param2, typename Param3, typename Param4>
	static DataStream Encapsule(const Param1& p1, const Param2& p2, const Param3& p3, const Param4& p4) {
		DataStream params;
		params << p1 << p2 << p3 << p4;
		return params;
	}
}

namespace { // hide from global scope
	typedef UINT32 BindID;
	const BindID BIND_ID_NULL = UINT32_MAX;
	struct BoundMessage {
		virtual void call(DataStream& data) const = 0;
		virtual ~BoundMessage() = default;
	};
	struct BoundMessage0 : BoundMessage {
		std::function<void(void)> callback;
		void call(DataStream& data) const override {
			callback();
		}
	};
	template<typename Param1>
	struct BoundMessage1 : BoundMessage {
		std::function<void(Param1)> callback;
		void call(DataStream& data) const override {
			Param1 p1;
			data >> p1;
			callback(p1);
		}
	};
	template<typename Param1, typename Param2>
	struct BoundMessage2 : BoundMessage {
		std::function<void(Param1, Param2)> callback;
		void call(DataStream& data) const override {
			Param1 p1;
			Param2 p2;
			data >> p1 >> p2;
			callback(p1, p2);
		}
	};
	template<typename Param1, typename Param2, typename Param3>
	struct BoundMessage3 : BoundMessage {
		std::function<void(Param1, Param2, Param3)> callback;
		void call(DataStream& data) const override {
			Param1 p1;
			Param2 p2;
			Param3 p3;
			data >> p1 >> p2 >> p3;
			callback(p1, p2, p3);
		}
	};
	template<typename Param1, typename Param2, typename Param3, typename Param4>
	struct BoundMessage4 : BoundMessage {
		std::function<void(Param1, Param2, Param3, Param4)> callback;
		void call(DataStream& data) const override {
			Param1 p1;
			Param2 p2;
			Param3 p3;
			Param4 p4;
			data >> p1 >> p2 >> p3 >> p4;
			callback(p1, p2, p3, p4);
		}
	};

	class MessageBindings {
	private:
		static const int MESSAGE_BINDING_ID = -1;
		std::vector<std::unique_ptr<BoundMessage>> bindings;

	private:
		bool assertHost(const MessageBindingUtility::I_NetworkObjectIdentifier& network) {
			const bool isHost = network.isHost();
			assert(isHost);
			if (!isHost)
				ErrorLogger::logWarning("Remote object tried calling host function!");
			return !isHost;
		}
		bool assertBindId(BindID bindId) const {
			const bool valid = (bindId != BIND_ID_NULL && bindId < (UINT32)bindings.size());
			assert(valid);
			if (!valid) {
				ErrorLogger::logWarning("Invalid bind id!");
			}
			return !valid;
		}

	public:
		void forwardMessage(BindID bindId, DataStream& data) const {
			if (assertBindId(bindId)) 
				return;

			bindings[bindId]->call(data);
		}

		BindID bind(std::function<void(void)> callback) {
			auto binding = std::make_unique<BoundMessage0>();
			binding->callback = callback;
			bindings.push_back(std::move(binding));
			BindID id = (UINT32)bindings.size() - 1;
			return id;
		}
		template<typename Param1>
		BindID bind(std::function<void(const Param1&)> callback) {
			auto binding = std::make_unique<BoundMessage1<Param1>>();
			binding->callback = callback;
			bindings.push_back(std::move(binding));
			BindID id = (UINT32)bindings.size() - 1;
			return id;
		}
		template<typename Param1, typename Param2>
		BindID bind(std::function<void(const Param1&, const Param2&)> callback) {
			auto binding = std::make_unique<BoundMessage2<Param1, Param2>>();
			binding->callback = callback;
			bindings.push_back(std::move(binding));
			BindID id = (UINT32)bindings.size() - 1;
			return id;
		}
		template<typename Param1, typename Param2, typename Param3>
		BindID bind(std::function<void(const Param1&, const Param2&, const Param3&)> callback) {
			auto binding = std::make_unique<BoundMessage3<Param1, Param2, Param3>>();
			binding->callback = callback;
			bindings.push_back(std::move(binding));
			BindID id = (UINT32)bindings.size() - 1;
			return id;
		}
		template<typename Param1, typename Param2, typename Param3, typename Param4>
		BindID bind(std::function<void(const Param1&, const Param2&, const Param3&, const Param4&)> callback) {
			auto binding = std::make_unique<BoundMessage4<Param1, Param2, Param3, Param4>>();
			binding->callback = callback;
			bindings.push_back(std::move(binding));
			BindID id = (UINT32)bindings.size() - 1;
			return id;
		}

		void multicast(const MessageBindingUtility::I_NetworkObjectIdentifier& netObject, BindID bindId, DataStream& params) {
			if (netObject.isConnected()) {
				if (assertHost(netObject))
					return;

				ObjectMessage msg = netObject.createInternalMessage(MESSAGE_BINDING_ID, NetworkMessageDestination::Clients);
				msg << bindId;
				if (!params.empty())
					msg.append(params.getDataPtr(), params.getDataSize());
				msg.send();
			}

			forwardMessage(bindId, params);
		}

		void owner(const MessageBindingUtility::I_NetworkObjectIdentifier& netObject, BindID bindId, DataStream& params) {
			if (netObject.isHost()) {
				// run function
				forwardMessage(bindId, params);
			}
			else {
				// forward to host
				ObjectMessage msg = netObject.createInternalMessage(MESSAGE_BINDING_ID, NetworkMessageDestination::Host);
				msg << bindId;
				if (!params.empty())
					msg.append(params.getDataPtr(), params.getDataSize());
				msg.send();
			}
		}
	};
}

class NetworkObjectIdentifier : public MessageBindingUtility::I_NetworkObjectIdentifier {
private:

	NetworkObjectAllocation::Enum m_allocationType = (NetworkObjectAllocation::Enum)0;
	NetworkID m_networkID = NETWORK_ID_NULL;
	bool m_isHost = false;
	ClientID m_clientId_owner = CLIENT_ID_NULL; // Note: Only relevant for dynamic network objects.

	MessageBindings m_messageBindings;

protected:
	/* Sends internal object message to destination. */
	ObjectMessage createInternalMessage(int packetType, NetworkMessageDestination destination, bool reliable = true) const override;
	/* Sends external object message to host. Used to send messages to other networked objects. Target networked object will receive it through onExternalMessage(). */
	ObjectMessage createExternalMessage(int packetType, const NetworkObjectIdentifier& receiverObject, bool reliable = true) const;

	/* Called when a message from internal host/client object is received */
	virtual void onInternalMessage(int type, DataStream& message) = 0;
	/* Called when a message from external network object is received */
	virtual void onExternalMessage(int type, NetworkID networkId_sender, DataStream& message) {};

	/*
	* Fetches availables messages and calls onInternalMessage/onExternalMessage method.
	* Use in update method of gameobject to fetch messages sent from host/client objects.
	*/
	void collectMessages();

	MessageBindings& getMessageBindings() { return m_messageBindings; }

public:
	/*
	* NOT TO BE USED IN GAMEOBJECT!
	* Returns unique network identifier.
	*/
	static NetworkID CreateNetworkID();

	/* Returns objects network id */
	NetworkID getNetworkID() const override;
	/*
	* NOT TO BE USED IN GAMEOBJECT!
	* Sets object as host.
	*/
	void setHost(NetworkID networkID, ClientID ownerId);
	void setHost(NetworkObjectStaticId::Enum staticNetworkId);

	/*
	* NOT TO BE USED IN GAMEOBJECT!
	* Sets object as client.
	*/
	void setClient(NetworkID networkID, ClientID ownerId);
	void setClient(NetworkObjectStaticId::Enum staticNetworkId);

	ClientID getOwner() const;

	/*
	* Returns true if host.
	* Host: local object. (local player is responsible for simulation of object)
	* Client: remote object. (object is synced with remote object)
	*/
	bool isHost() const override;

	bool isConnected() const override;

	NetworkObjectIdentifier();
	virtual ~NetworkObjectIdentifier();
};

#define BIND_MULTICAST(FUNCTION) \
	void multicast_##FUNCTION(); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind(std::bind(&std::remove_pointer<decltype(this)>::type::multicast_##FUNCTION, this)); \
	void FUNCTION() { \
		DataStream data = MessageBindingUtility::Encapsule(); \
		NetworkObjectIdentifier::getMessageBindings().multicast(*this, m_bindId_##FUNCTION, data); \
	}
#define BIND_MULTICAST1(FUNCTION, PARAM1) \
	void multicast_##FUNCTION(const PARAM1& p1); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1>(std::bind(&std::remove_pointer<decltype(this)>::type::multicast_##FUNCTION, this, std::placeholders::_1)); \
	void FUNCTION(const PARAM1& p1) { \
		DataStream data = MessageBindingUtility::Encapsule(p1); \
		NetworkObjectIdentifier::getMessageBindings().multicast(*this, m_bindId_##FUNCTION, data); \
	}
#define BIND_MULTICAST2(FUNCTION, PARAM1, PARAM2) \
	void multicast_##FUNCTION(const PARAM1& p1, const PARAM2& p2); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1, PARAM2>(std::bind(&std::remove_pointer<decltype(this)>::type::multicast_##FUNCTION, this, std::placeholders::_1, std::placeholders::_2)); \
	void FUNCTION(const PARAM1& p1, const PARAM2& p2) { \
		DataStream data = MessageBindingUtility::Encapsule(p1, p2); \
		NetworkObjectIdentifier::getMessageBindings().multicast(*this, m_bindId_##FUNCTION, data); \
	}
#define BIND_MULTICAST3(FUNCTION, PARAM1, PARAM2, PARAM3) \
	void multicast_##FUNCTION(const PARAM1& p1, const PARAM2& p2, const PARAM3& p3); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1, PARAM2, PARAM3>(std::bind(&std::remove_pointer<decltype(this)>::type::multicast_##FUNCTION, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)); \
	void FUNCTION(const PARAM1& p1, const PARAM2& p2, const PARAM3& p3) { \
		DataStream data = MessageBindingUtility::Encapsule(p1, p2, p3); \
		NetworkObjectIdentifier::getMessageBindings().multicast(*this, m_bindId_##FUNCTION, data); \
	}
#define BIND_MULTICAST4(FUNCTION, PARAM1, PARAM2, PARAM3, PARAM4) \
	void multicast_##FUNCTION(const PARAM1& p1, const PARAM2& p2, const PARAM3& p3, const PARAM4& p4); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1, PARAM2, PARAM3, PARAM4>(std::bind(&std::remove_pointer<decltype(this)>::type::multicast_##FUNCTION, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4)); \
	void FUNCTION(const PARAM1& p1, const PARAM2& p2, const PARAM3& p3, const PARAM4& p4) { \
		DataStream data = MessageBindingUtility::Encapsule(p1, p2, p3, p4); \
		NetworkObjectIdentifier::getMessageBindings().multicast(*this, m_bindId_##FUNCTION, data); \
	}

#define BIND_OWNER(FUNCTION) \
	void owner_##FUNCTION(); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind(std::bind(&std::remove_pointer<decltype(this)>::type::owner_##FUNCTION, this)); \
	void FUNCTION() { \
		DataStream data = MessageBindingUtility::Encapsule(); \
		NetworkObjectIdentifier::getMessageBindings().owner(*this, m_bindId_##FUNCTION, data); \
	}
#define BIND_OWNER1(FUNCTION, PARAM1) \
	void owner_##FUNCTION(const PARAM1& p1); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1>(std::bind(&std::remove_pointer<decltype(this)>::type::owner_##FUNCTION, this, std::placeholders::_1)); \
	void FUNCTION(const PARAM1& p1) { \
		DataStream data = MessageBindingUtility::Encapsule(p1); \
		NetworkObjectIdentifier::getMessageBindings().owner(*this, m_bindId_##FUNCTION, data); \
	}
#define BIND_OWNER2(FUNCTION, PARAM1, PARAM2) \
	void owner_##FUNCTION(const PARAM1& p1, const PARAM2& p2); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1, PARAM2>(std::bind(&std::remove_pointer<decltype(this)>::type::owner_##FUNCTION, this, std::placeholders::_1, std::placeholders::_2)); \
	void FUNCTION(const PARAM1& p1, const PARAM2& p2) { \
		DataStream data = MessageBindingUtility::Encapsule(p1, p2); \
		NetworkObjectIdentifier::getMessageBindings().owner(*this, m_bindId_##FUNCTION, data); \
	}
#define BIND_OWNER3(FUNCTION, PARAM1, PARAM2, PARAM3) \
	void owner_##FUNCTION(const PARAM1& p1, const PARAM2& p2, const PARAM3& p3); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1, PARAM2, PARAM3>(std::bind(&std::remove_pointer<decltype(this)>::type::owner_##FUNCTION, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)); \
	void FUNCTION(const PARAM1& p1, const PARAM2& p2, const PARAM3& p3) { \
		DataStream data = MessageBindingUtility::Encapsule(p1, p2, p3); \
		NetworkObjectIdentifier::getMessageBindings().owner(*this, m_bindId_##FUNCTION, data); \
	}
#define BIND_OWNER4(FUNCTION, PARAM1, PARAM2, PARAM3, PARAM4) \
	void owner_##FUNCTION(const PARAM1& p1, const PARAM2& p2, const PARAM3& p3, const PARAM4& p4); \
	BindID m_bindId_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1, PARAM2, PARAM3, PARAM4>(std::bind(&std::remove_pointer<decltype(this)>::type::owner_##FUNCTION, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4)); \
	void FUNCTION(const PARAM1& p1, const PARAM2& p2, const PARAM3& p3, const PARAM4& p4) { \
		DataStream data = MessageBindingUtility::Encapsule(p1, p2, p3, p4); \
		NetworkObjectIdentifier::getMessageBindings().owner(*this, m_bindId_##FUNCTION, data); \
	}
