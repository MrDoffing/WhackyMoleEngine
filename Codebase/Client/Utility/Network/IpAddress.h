#pragma once

class IpAddress {
private:
	uint32_t m_ip;

public:
	uint32_t getInt() const;
	std::string getString() const;

	static uint32_t Parse(std::string ipAddressString);

	IpAddress& operator=(const uint32_t& v);

	operator uint32_t() const;

	IpAddress(unsigned char p1, unsigned char p2, unsigned char p3, unsigned char p4);
	IpAddress(std::string ipString);
	IpAddress(uint32_t ip = 0);
};