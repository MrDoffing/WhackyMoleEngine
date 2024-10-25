#pragma once
#include "DataStream.h"
#include "NetworkUtility.h"
#include "ObjectMessage.h"

class I_NetworkObjectIdentifier {
public:
	virtual ObjectMessage createInternalMessage(int packetType, ClientToServer::NetworkMessageDestination destination, bool reliable = true) const = 0;
	virtual NetworkID getNetworkID() const = 0;
	virtual bool isHost() const = 0;
};

namespace { // hide from global scope
	enum Replication {
		Multicast, // All clients will receive the message. Only the owner may use this.
		Owner // Only the owner of the object will receive the message.
	};

	typedef int BindReturn;
	const BindReturn BindReturnValue = 0;
	struct BoundMessage {
		int msgId = 0;
		virtual void call(DataStream& data) const = 0;
		virtual ~BoundMessage() {}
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
		bool assertHost(const I_NetworkObjectIdentifier& network) {
			const bool isHost = network.isHost();
			assert(isHost);
			if (!isHost)
				LOG_WARNING("Remote object tried calling host function!");
			return !isHost;
		}

	public:
		void forwardMessage(int msgId, DataStream& data) const {
			auto iter = std::find_if(bindings.begin(), bindings.end(), [=](const auto& item) { return item->msgId == msgId; });
			if (iter != bindings.end()) {
				(*iter)->call(data);
			}
			else {
				LOG_WARNING("Didn't find message binding!");
			}
		}

		template<typename Param1>
		BindReturn bind(int msgId, std::function<void(const Param1&)> callback) {
			auto binding = std::make_unique<BoundMessage1<Param1>>();
			binding->msgId = msgId;
			binding->callback = callback;
			bindings.push_back(std::move(binding));
			return BindReturnValue;
		}

		template<typename Param1>
		void multicast(const I_NetworkObjectIdentifier& netObject, int msgId, const Param1& p1) {
			if (assertHost(netObject))
				return;

			DataStream params;
			params << p1;

			ObjectMessage msg = netObject.createInternalMessage(MESSAGE_BINDING_ID, ClientToServer::Clients);
			msg << msgId;
			msg.append(params.getDataPtr(), params.getDataSize());
			msg.send();

			forwardMessage(msgId, params);
		}

		template<typename Param1>
		void owner(const I_NetworkObjectIdentifier& netObject, int msgId, const Param1& p1) {
			DataStream params;
			params << p1;

			if (netObject.isHost()) {
				// run function
				forwardMessage(msgId, params);
			}
			else {
				// forward to host
				ObjectMessage msg = netObject.createInternalMessage(MESSAGE_BINDING_ID, ClientToServer::Host);
				msg << msgId;
				msg.append(params.getDataPtr(), params.getDataSize());
				msg.send();
			}
		}
	};
}

class NetworkObjectIdentifier : public I_NetworkObjectIdentifier {
private:

	NetworkObjectAllocation::Enum m_allocationType = (NetworkObjectAllocation::Enum)0;
	NetworkID m_networkID = NETWORK_ID_NULL;
	bool m_isHost = false;

	MessageBindings m_messageBindings;

protected:
	/* Sends internal object message to destination. */
public:
	ObjectMessage createInternalMessage(int packetType, ClientToServer::NetworkMessageDestination destination, bool reliable = true) const override;
protected:
	/* Sends external object message to host. Used to send messages to other networked objects. Target networked object will receive it through onExternalMessage(). */
	ObjectMessage createExternalMessage(int packetType, const NetworkObjectIdentifier& receiverObject, bool reliable = true) const;

	/* Called when a message from internal host/client object is received */
	virtual void onInternalMessage(int type, DataStream& message) = 0;
	/* Called when a message from external network object is received */
	virtual void onExternalMessage(int type, NetworkID networkId_sender, DataStream& message) {};

	/*
	* Fetches availables messages and calls onMessage/onRemoteMessage method.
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
	void setHost(NetworkID networkID);
	void setHost(NetworkObjectStaticId::Enum staticNetworkId);

	/*
	* NOT TO BE USED IN GAMEOBJECT!
	* Sets object as client.
	*/
	void setClient(NetworkID networkID);
	void setClient(NetworkObjectStaticId::Enum staticNetworkId);

	/*
	* Returns true if host.
	* Host: local object. (local player is responsible for simulation of object)
	* Client: remote object. (object is synced with remote object)
	*/
	bool isHost() const override;

	NetworkObjectIdentifier();
	virtual ~NetworkObjectIdentifier();
};

#define BIND_MULTICAST(MESSAGE, FUNCTION, PARAM1) \
	void multicast_##FUNCTION(const PARAM1& p1); \
	BindReturn m_bind_return_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1>(static_cast<int>(MESSAGE), std::bind(&std::remove_pointer<decltype(this)>::type::multicast_##FUNCTION, this, std::placeholders::_1)); \
	void FUNCTION(const PARAM1& p1) { \
		NetworkObjectIdentifier::getMessageBindings().multicast(*this, static_cast<int>(MESSAGE), p1); \
	}

#define BIND_OWNER(MESSAGE, FUNCTION, PARAM1) \
	void owner_##FUNCTION(const PARAM1& p1); \
	BindReturn m_bind_return_##FUNCTION = NetworkObjectIdentifier::getMessageBindings().bind<PARAM1>(static_cast<int>(MESSAGE), std::bind(&std::remove_pointer<decltype(this)>::type::owner_##FUNCTION, this, std::placeholders::_1)); \
	void FUNCTION(const PARAM1& p1) { \
		NetworkObjectIdentifier::getMessageBindings().owner(*this, static_cast<int>(MESSAGE), p1); \
	}
